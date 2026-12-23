#ifndef PARKINGSERVER_H
#define PARKINGSERVER_H

#include <QTcpServer>
#include <QVector>
#include <QHash>
#include <QMutex>
#include <QJsonObject>

class ServerWorker;
class QThread;

// TCP 服务器：接受模拟器连接，每个连接一个线程（moveToThread）。
class ParkingServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ParkingServer(QObject *parent = nullptr);
    ~ParkingServer() override;

    void stopServer();
    void sendToAll(const QJsonObject &obj);
    int clientCount();

signals:
    void jsonReceived(const QJsonObject &doc);
    void logMessage(const QString &msg);
    void clientCountChanged(int n);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void onWorkerClosed(ServerWorker *w);

private:
    QVector<ServerWorker *> m_clients;              // 由 m_mutex 保护
    QHash<ServerWorker *, QThread *> m_threads;
    QMutex m_mutex;
};

#endif // PARKINGSERVER_H
