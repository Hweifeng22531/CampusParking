#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QObject>
#include <QJsonObject>
#include <QTcpSocket>

// 一个设备端连接一个 ServerWorker，被 moveToThread 到独立 QThread 里运行。
class ServerWorker : public QObject
{
    Q_OBJECT
public:
    explicit ServerWorker(QObject *parent = nullptr);
    ~ServerWorker() override;

public slots:
    void init(qintptr socketDescriptor);
    void sendJson(const QJsonObject &obj);

signals:
    void jsonReceived(const QJsonObject &doc);
    void logMessage(const QString &msg);
    void closed(ServerWorker *self);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *m_socket = nullptr;
};

#endif // SERVERWORKER_H
