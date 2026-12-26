#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QHash>
#include <QStringList>
#include <QJsonObject>

#include "parkingprotocol.h"

// 一个虚拟车位传感器节点
struct SimSpot {
    QString id;
    QString state = QStringLiteral("free");   // free / occupied / reserved
    qint64  reservedUntil = 0;
    bool    silent = false;                   // true = 模拟离线：不再发任何消息
    bool    held = false;                     // true = 锁定状态，不参与随机车辆进出（便于复现测试）
    int     seq = 0;                          // 每个节点的消息序号
    qint64  lastBeat = 0;
};

// 独立运行的模拟器进程：通过 TCP 向 ParkingMonitor 发送结构化 JSON 消息。
class ParkingSimulator : public QObject
{
    Q_OBJECT
public:
    explicit ParkingSimulator(QObject *parent = nullptr);
    void start();

public slots:
    void handleLine(const QString &line);   // 也被 main.cpp 的 stdin 线程投递调用

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void tick();

private:
    void connectToServer();
    void send(const QJsonObject &obj);
    void sendTelemetry(SimSpot &s);
    void sendHeartbeat(SimSpot &s);
    void setState(SimSpot &s, const QString &state, qint64 until = 0);
    void handleCommand(const QJsonObject &doc);
    void printHelp();

    QTcpSocket *m_socket = nullptr;
    QTimer     *m_timer  = nullptr;
    QHash<QString, SimSpot> m_spots;
    QStringList m_order;          // 固定顺序：A-01 ... C-08
};

#endif // SIMULATOR_H
