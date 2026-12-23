#ifndef DATABASE_H
#define DATABASE_H

#include <QString>
#include <QSqlDatabase>
#include <QVector>
#include "spotinfo.h"

struct DbEvent {
    qint64 ts = 0;
    QString spot;
    QString oldState;
    QString newState;
    QString source;
};

struct DbStat {
    qint64 ts = 0;
    int occupied = 0;
    int freeCount = 0;
    int offline = 0;
};

// SQLite 持久化：车位当前状态、状态事件、告警、命令记录、统计采样
class Database
{
public:
    Database();
    ~Database();

    bool open(const QString &path);
    void close();

    void saveSpot(const SpotInfo &s);
    QVector<SpotInfo> loadSpots();

    void addEvent(qint64 ts, const QString &spot, const QString &oldState,
                  const QString &newState, const QString &source);
    qint64 addAlarm(qint64 ts, const QString &spot, const QString &kind, const QString &message);
    void ackAlarm(qint64 alarmId);
    void addCommand(qint64 ts, const QString &spot, const QString &command, int seq,
                    const QString &status, const QString &error);
    void updateCommand(int seq, const QString &status, const QString &error);
    void addStat(qint64 ts, int occupied, int freeCount, int offline);
    QVector<DbEvent> recentEvents(int limit);
    QVector<DbStat> recentStats(int limit);

private:
    QSqlDatabase m_db;
    bool m_open = false;
};

#endif // DATABASE_H
