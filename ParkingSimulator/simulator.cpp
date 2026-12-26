#include "simulator.h"

#include <QDataStream>
#include <QJsonDocument>
#include <QJsonArray>
#include <QRandomGenerator>
#include <QCoreApplication>
#include <QDebug>

ParkingSimulator::ParkingSimulator(QObject *parent)
    : QObject(parent)
{
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ParkingSimulator::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ParkingSimulator::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ParkingSimulator::onReadyRead);

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &ParkingSimulator::tick);
    m_timer->start(1000);

    m_order = Parking::allSpotIds();
    for (const QString &id : m_order) {
        SimSpot s;
        s.id = id;
        // 初始状态随机：约 1/3 占用，其余空闲
        s.state = (QRandomGenerator::global()->bounded(100) < 35)
                      ? QStringLiteral("occupied") : QStringLiteral("free");
        m_spots.insert(id, s);
    }
}

void ParkingSimulator::printHelp()
{
    qInfo().noquote() << QStringLiteral(
        "========== 停车位模拟器命令（直接输入后回车）==========\n"
        "  help                显示本帮助\n"
        "  offline A-03        让 A-03 节点离线（不再发消息，15 秒后监测端判离线）\n"
        "  online  A-03        恢复 A-03 节点\n"
        "  occupy  A-03        把 A-03 设为占用\n"
        "  leave   A-03        把 A-03 设为空闲\n"
        "  reserve A-03 5      预约 A-03 5 分钟\n"
        "  hold    A-03        锁定 A-03（不参与随机进出，便于做超时占用测试）\n"
        "  unhold  A-03        解除锁定\n"
        "  status              打印全部车位状态\n"
        "  quit                退出模拟器\n"
        "======================================================");
}

void ParkingSimulator::start()
{
    printHelp();
    connectToServer();
}

void ParkingSimulator::connectToServer()
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->abort();
    m_socket->connectToHost(QStringLiteral("127.0.0.1"), Parking::kPort);
}

void ParkingSimulator::onConnected()
{
    qInfo().noquote() << QStringLiteral("[模拟器] 已连接监测端 127.0.0.1:%1，开始上报 %2 个车位")
                             .arg(Parking::kPort).arg(m_order.size());
    // 连上后先把全部车位状态上报一遍
    for (const QString &id : m_order) {
        SimSpot &s = m_spots[id];
        s.lastBeat = Parking::nowMs();
        sendTelemetry(s);
    }
}

void ParkingSimulator::onDisconnected()
{
    qInfo().noquote() << QStringLiteral("[模拟器] 与监测端的连接断开，2 秒后重连…");
    QTimer::singleShot(2000, this, [this]() {
        if (m_socket->state() == QAbstractSocket::UnconnectedState)
            connectToServer();
    });
}

void ParkingSimulator::send(const QJsonObject &obj)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);
    stream << QJsonDocument(obj).toJson(QJsonDocument::Compact);
}

void ParkingSimulator::sendTelemetry(SimSpot &s)
{
    if (s.silent)
        return;
    QJsonObject payload;
    payload[QStringLiteral("state")] = s.state;
    if (s.state == QStringLiteral("reserved"))
        payload[QStringLiteral("until")] = static_cast<double>(s.reservedUntil);

    QJsonObject obj;
    obj[QStringLiteral("msg_type")]   = QStringLiteral("telemetry");
    obj[QStringLiteral("device_id")]  = s.id;
    obj[QStringLiteral("seq")]        = ++s.seq;
    obj[QStringLiteral("timestamp")]  = static_cast<double>(Parking::nowMs());
    obj[QStringLiteral("payload")]    = payload;
    send(obj);

    qInfo().noquote() << QStringLiteral("[发→] telemetry %1 state=%2 seq=%3")
                             .arg(s.id, s.state).arg(s.seq);
}

void ParkingSimulator::sendHeartbeat(SimSpot &s)
{
    if (s.silent)
        return;
    QJsonObject obj;
    obj[QStringLiteral("msg_type")]   = QStringLiteral("heartbeat");
    obj[QStringLiteral("device_id")]  = s.id;
    obj[QStringLiteral("seq")]        = ++s.seq;
    obj[QStringLiteral("timestamp")]  = static_cast<double>(Parking::nowMs());
    send(obj);
    s.lastBeat = Parking::nowMs();
}

void ParkingSimulator::setState(SimSpot &s, const QString &state, qint64 until)
{
    s.state = state;
    s.reservedUntil = until;
    sendTelemetry(s);
}

void ParkingSimulator::tick()
{
    const qint64 now = Parking::nowMs();

    for (const QString &id : m_order) {
        SimSpot &s = m_spots[id];
        if (s.silent)
            continue;                              // 离线演示：不发心跳也不变化

        // 预约到期 → 自动释放为空闲
        if (s.state == QStringLiteral("reserved") && s.reservedUntil > 0 && now >= s.reservedUntil) {
            qInfo().noquote() << QStringLiteral("[模拟器] %1 预约到期，自动释放").arg(s.id);
            setState(s, QStringLiteral("free"));
            continue;
        }

        // 随机模拟车辆进出：每车位每秒 1.5% 概率变一次（held 的车位不参与）
        if (!s.held && s.state != QStringLiteral("reserved")) {
            const int dice = QRandomGenerator::global()->bounded(1000);
            if (dice < 15) {
                const QString next = (s.state == QStringLiteral("free"))
                                         ? QStringLiteral("occupied") : QStringLiteral("free");
                setState(s, next);
                continue;
            }
        }

        // 心跳：每 5 秒一次
        if (now - s.lastBeat >= Parking::kHeartbeatMs)
            sendHeartbeat(s);
    }
}

void ParkingSimulator::onReadyRead()
{
    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);

    for (;;) {
        stream.startTransaction();
        QByteArray jsonData;
        stream >> jsonData;
        if (!stream.commitTransaction())
            break;

        const QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if (!doc.isObject())
            continue;
        if (doc.object().value(QStringLiteral("msg_type")).toString() == QStringLiteral("command"))
            handleCommand(doc.object());
    }
}

void ParkingSimulator::handleCommand(const QJsonObject &doc)
{
    const QString id = doc.value(QStringLiteral("device_id")).toString();
    const QString command = doc.value(QStringLiteral("command")).toString();
    const int seq = doc.value(QStringLiteral("seq")).toInt(-1);

    QJsonObject ack;
    ack[QStringLiteral("msg_type")]  = QStringLiteral("ack");
    ack[QStringLiteral("device_id")] = id;
    ack[QStringLiteral("seq")]       = seq;
    ack[QStringLiteral("timestamp")] = static_cast<double>(Parking::nowMs());

    if (!m_spots.contains(id)) {
        ack[QStringLiteral("ok")] = false;
        ack[QStringLiteral("error")] = QStringLiteral("unknown device");
        send(ack);
        return;
    }

    SimSpot &s = m_spots[id];

    if (command == QStringLiteral("reserve")) {
        const int minutes = doc.value(QStringLiteral("params")).toObject()
                                .value(QStringLiteral("minutes")).toInt(5);
        if (s.state != QStringLiteral("free")) {
            ack[QStringLiteral("ok")] = false;
            ack[QStringLiteral("error")] = QStringLiteral("车位不是空闲状态，不能预约");
            send(ack);
            qInfo().noquote() << QStringLiteral("[收到命令] reserve %1 失败（非空闲）").arg(id);
            return;
        }
        setState(s, QStringLiteral("reserved"), Parking::nowMs() + qint64(minutes) * 60000);
        ack[QStringLiteral("ok")] = true;
        ack[QStringLiteral("error")] = QString();
        send(ack);
        qInfo().noquote() << QStringLiteral("[收到命令] reserve %1 %2 分钟 → ack ok").arg(id).arg(minutes);
    } else if (command == QStringLiteral("release")) {
        setState(s, QStringLiteral("free"));
        ack[QStringLiteral("ok")] = true;
        ack[QStringLiteral("error")] = QString();
        send(ack);
        qInfo().noquote() << QStringLiteral("[收到命令] release %1 → ack ok").arg(id);
    } else {
        ack[QStringLiteral("ok")] = false;
        ack[QStringLiteral("error")] = QStringLiteral("unknown command");
        send(ack);
    }
}

void ParkingSimulator::handleLine(const QString &line)
{
    const QStringList parts = line.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (parts.isEmpty())
        return;
    const QString cmd = parts.value(0).toLower();

    if (cmd == QStringLiteral("help")) {
        printHelp();
        return;
    }
    if (cmd == QStringLiteral("quit") || cmd == QStringLiteral("exit")) {
        qApp->quit();
        return;
    }
    if (cmd == QStringLiteral("status")) {
        for (const QString &id : m_order) {
            const SimSpot &s = m_spots[id];
            qInfo().noquote() << QStringLiteral("  %1  %2%3").arg(id, s.state,
                                s.silent ? QStringLiteral(" [静默/离线演示]") : QString());
        }
        return;
    }
    if (parts.size() < 2) {
        qInfo().noquote() << QStringLiteral("用法不对，输入 help 查看命令");
        return;
    }

    const QString id = parts.value(1).toUpper();
    if (!m_spots.contains(id)) {
        qInfo().noquote() << QStringLiteral("没有这个车位：%1").arg(id);
        return;
    }
    SimSpot &s = m_spots[id];

    if (cmd == QStringLiteral("offline")) {
        s.silent = true;
        qInfo().noquote() << QStringLiteral("[模拟器] %1 已静默（不再发消息），监测端约 15 秒后判离线").arg(id);
    } else if (cmd == QStringLiteral("online")) {
        s.silent = false;
        s.lastBeat = Parking::nowMs();
        sendTelemetry(s);
        qInfo().noquote() << QStringLiteral("[模拟器] %1 已恢复上报").arg(id);
    } else if (cmd == QStringLiteral("hold")) {
        s.held = true;
        qInfo().noquote() << QStringLiteral("[模拟器] %1 已锁定（不再随机变化）").arg(id);
    } else if (cmd == QStringLiteral("unhold")) {
        s.held = false;
        qInfo().noquote() << QStringLiteral("[模拟器] %1 已解除锁定").arg(id);
    } else if (cmd == QStringLiteral("occupy")) {
        setState(s, QStringLiteral("occupied"));
    } else if (cmd == QStringLiteral("leave")) {
        setState(s, QStringLiteral("free"));
    } else if (cmd == QStringLiteral("reserve")) {
        const int minutes = parts.value(2).toInt();
        const int m = minutes > 0 ? minutes : 5;
        setState(s, QStringLiteral("reserved"), Parking::nowMs() + qint64(m) * 60000);
        qInfo().noquote() << QStringLiteral("[模拟器] %1 已预约 %2 分钟").arg(id).arg(m);
    } else {
        qInfo().noquote() << QStringLiteral("未知命令：%1，输入 help 查看").arg(cmd);
    }
}
