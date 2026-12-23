#include "parkingserver.h"
#include "serverworker.h"

#include <QThread>
#include <QMutexLocker>

ParkingServer::ParkingServer(QObject *parent)
    : QTcpServer(parent)
{
    qRegisterMetaType<ServerWorker *>("ServerWorker*");
}

ParkingServer::~ParkingServer()
{
    stopServer();
}

void ParkingServer::incomingConnection(qintptr socketDescriptor)
{
    auto *worker = new ServerWorker;              // 不设 parent，随后 moveToThread
    auto *thread = new QThread(this);
    worker->moveToThread(thread);

    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &ServerWorker::jsonReceived, this, &ParkingServer::jsonReceived, Qt::QueuedConnection);
    connect(worker, &ServerWorker::logMessage, this, &ParkingServer::logMessage, Qt::QueuedConnection);
    connect(worker, &ServerWorker::closed, this, &ParkingServer::onWorkerClosed, Qt::QueuedConnection);

    thread->start();

    // socket 必须在 worker 所属线程里创建
    QMetaObject::invokeMethod(worker, [worker, socketDescriptor]() {
        worker->init(socketDescriptor);
    }, Qt::QueuedConnection);

    int n = 0;
    {
        QMutexLocker locker(&m_mutex);
        m_clients.append(worker);
        m_threads.insert(worker, thread);
        n = m_clients.size();
    }
    emit logMessage(QStringLiteral("新的设备端连接接入"));
    emit clientCountChanged(n);
}

void ParkingServer::sendToAll(const QJsonObject &obj)
{
    QVector<ServerWorker *> targets;
    {
        QMutexLocker locker(&m_mutex);       // 锁内只拷贝快照，锁外投递
        targets = m_clients;
    }
    for (ServerWorker *w : targets) {
        QMetaObject::invokeMethod(w, [w, obj]() { w->sendJson(obj); }, Qt::QueuedConnection);
    }
}

int ParkingServer::clientCount()
{
    QMutexLocker locker(&m_mutex);
    return m_clients.size();
}

void ParkingServer::onWorkerClosed(ServerWorker *w)
{
    QThread *thread = nullptr;
    int n = 0;
    {
        QMutexLocker locker(&m_mutex);
        if (!m_clients.removeOne(w))              // 去重：close 信号可能触发两次
            return;
        thread = m_threads.take(w);
        n = m_clients.size();
    }
    emit clientCountChanged(n);
    if (thread) {
        connect(thread, &QThread::finished, thread, &QObject::deleteLater);
        thread->quit();
    }
}

void ParkingServer::stopServer()
{
    close();
    QHash<ServerWorker *, QThread *> threads;
    {
        QMutexLocker locker(&m_mutex);
        threads = m_threads;
        m_threads.clear();
        m_clients.clear();
    }
    for (QThread *t : threads) {
        t->quit();
        t->wait(2000);
    }
    emit clientCountChanged(0);
}
