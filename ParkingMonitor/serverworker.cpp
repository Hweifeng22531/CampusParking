#include "serverworker.h"

#include <QDataStream>
#include <QJsonDocument>

ServerWorker::ServerWorker(QObject *parent)
    : QObject(parent)
{
}

ServerWorker::~ServerWorker() = default;

void ServerWorker::init(qintptr socketDescriptor)
{
    m_socket = new QTcpSocket(this);
    if (!m_socket->setSocketDescriptor(socketDescriptor)) {
        emit logMessage(QStringLiteral("设备端 socket 初始化失败"));
        emit closed(this);
        return;
    }
    connect(m_socket, &QTcpSocket::readyRead, this, &ServerWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ServerWorker::onDisconnected);
    emit logMessage(QStringLiteral("设备端连接已建立"));
}

void ServerWorker::onReadyRead()
{
    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);

    for (;;) {
        stream.startTransaction();
        QByteArray jsonData;
        stream >> jsonData;
        if (!stream.commitTransaction())     // 半包，等下一次 readyRead
            break;

        emit logMessage(QStringLiteral("← ") + QString::fromUtf8(jsonData));

        const QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if (!doc.isObject()) {
            emit logMessage(QStringLiteral("非法 JSON（不是对象），已忽略"));
            continue;
        }
        emit jsonReceived(doc.object());
    }
}

void ServerWorker::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);
    stream << QJsonDocument(obj).toJson(QJsonDocument::Compact);
}

void ServerWorker::onDisconnected()
{
    emit logMessage(QStringLiteral("设备端连接断开"));
    emit closed(this);
}
