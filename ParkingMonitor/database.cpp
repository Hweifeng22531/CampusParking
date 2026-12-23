#include "database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

Database::Database() = default;

Database::~Database()
{
    close();
}

bool Database::open(const QString &path)
{
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("parking_db"));
    m_db.setDatabaseName(path);
    if (!m_db.open()) {
        qWarning() << "Database::open failed:" << m_db.lastError().text();
        return false;
    }
    m_open = true;

    QSqlQuery q(m_db);
    q.exec(QStringLiteral("PRAGMA journal_mode=WAL"));

    const QStringList ddl = {
        QStringLiteral("CREATE TABLE IF NOT EXISTS spot("
                       "id TEXT PRIMARY KEY, area TEXT, state TEXT, online INTEGER, "
                       "updated_at INTEGER, occupied_since INTEGER, reserved_until INTEGER, last_seq INTEGER)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS event("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, ts INTEGER, spot_id TEXT, "
                       "old_state TEXT, new_state TEXT, source TEXT)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS alarm("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, ts INTEGER, spot_id TEXT, "
                       "kind TEXT, message TEXT, acked INTEGER DEFAULT 0)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS command_log("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, ts INTEGER, spot_id TEXT, "
                       "command TEXT, seq INTEGER, status TEXT, error TEXT)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS stat("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, ts INTEGER, occupied INTEGER, "
                       "free_count INTEGER, offline INTEGER)"),
    };
    for (const QString &sql : ddl) {
        if (!q.exec(sql))
            qWarning() << "DDL failed:" << q.lastError().text() << sql;
    }
    return true;
}

void Database::close()
{
    if (m_open) {
        m_db.close();
        m_open = false;
    }
    m_db = QSqlDatabase();          // 释放本对象持有的连接引用，否则 removeDatabase 会报警告
    if (QSqlDatabase::contains(QStringLiteral("parking_db"))) {
        QSqlDatabase::removeDatabase(QStringLiteral("parking_db"));
    }
}

void Database::saveSpot(const SpotInfo &s)
{
    if (!m_open)
        return;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO spot(id,area,state,online,updated_at,occupied_since,reserved_until,last_seq) "
        "VALUES(?,?,?,?,?,?,?,?)"));
    q.addBindValue(s.id);
    q.addBindValue(s.area);
    q.addBindValue(s.state);
    q.addBindValue(s.online ? 1 : 0);
    q.addBindValue(s.updatedAt);
    q.addBindValue(s.occupiedSince);
    q.addBindValue(s.reservedUntil);
    q.addBindValue(s.lastSeq);
    if (!q.exec())
        qWarning() << "saveSpot failed:" << q.lastError().text();
}

QVector<SpotInfo> Database::loadSpots()
{
    QVector<SpotInfo> out;
    if (!m_open)
        return out;
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral(
            "SELECT id,area,state,online,updated_at,occupied_since,reserved_until,last_seq FROM spot"))) {
        qWarning() << "loadSpots failed:" << q.lastError().text();
        return out;
    }
    while (q.next()) {
        SpotInfo s;
        s.id = q.value(0).toString();
        s.area = q.value(1).toString();
        s.state = q.value(2).toString();
        s.online = false;                     // 刚启动时设备还没连上，一律按离线显示
        s.updatedAt = q.value(4).toLongLong();
        s.occupiedSince = q.value(5).toLongLong();
        s.reservedUntil = q.value(6).toLongLong();
        s.lastSeq = q.value(7).toInt();
        out.append(s);
    }
    return out;
}

void Database::addEvent(qint64 ts, const QString &spot, const QString &oldState,
                        const QString &newState, const QString &source)
{
    if (!m_open)
        return;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO event(ts,spot_id,old_state,new_state,source) VALUES(?,?,?,?,?)"));
    q.addBindValue(ts);
    q.addBindValue(spot);
    q.addBindValue(oldState);
    q.addBindValue(newState);
    q.addBindValue(source);
    if (!q.exec())
        qWarning() << "addEvent failed:" << q.lastError().text();
}

qint64 Database::addAlarm(qint64 ts, const QString &spot, const QString &kind, const QString &message)
{
    if (!m_open)
        return -1;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO alarm(ts,spot_id,kind,message,acked) VALUES(?,?,?,?,0)"));
    q.addBindValue(ts);
    q.addBindValue(spot);
    q.addBindValue(kind);
    q.addBindValue(message);
    if (!q.exec()) {
        qWarning() << "addAlarm failed:" << q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

void Database::ackAlarm(qint64 alarmId)
{
    if (!m_open)
        return;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE alarm SET acked=1 WHERE id=?"));
    q.addBindValue(alarmId);
    q.exec();
}

void Database::addCommand(qint64 ts, const QString &spot, const QString &command, int seq,
                          const QString &status, const QString &error)
{
    if (!m_open)
        return;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO command_log(ts,spot_id,command,seq,status,error) VALUES(?,?,?,?,?,?)"));
    q.addBindValue(ts);
    q.addBindValue(spot);
    q.addBindValue(command);
    q.addBindValue(seq);
    q.addBindValue(status);
    q.addBindValue(error);
    q.exec();
}

void Database::updateCommand(int seq, const QString &status, const QString &error)
{
    if (!m_open)
        return;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE command_log SET status=?, error=? WHERE seq=?"));
    q.addBindValue(status);
    q.addBindValue(error);
    q.addBindValue(seq);
    q.exec();
}

void Database::addStat(qint64 ts, int occupied, int freeCount, int offline)
{
    if (!m_open)
        return;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO stat(ts,occupied,free_count,offline) VALUES(?,?,?,?)"));
    q.addBindValue(ts);
    q.addBindValue(occupied);
    q.addBindValue(freeCount);
    q.addBindValue(offline);
    q.exec();
}

QVector<DbEvent> Database::recentEvents(int limit)
{
    QVector<DbEvent> out;
    if (!m_open)
        return out;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT ts,spot_id,old_state,new_state,source FROM event ORDER BY id DESC LIMIT ?"));
    q.addBindValue(limit);
    if (!q.exec())
        return out;
    while (q.next()) {
        DbEvent e;
        e.ts = q.value(0).toLongLong();
        e.spot = q.value(1).toString();
        e.oldState = q.value(2).toString();
        e.newState = q.value(3).toString();
        e.source = q.value(4).toString();
        out.append(e);
    }
    return out;
}

QVector<DbStat> Database::recentStats(int limit)
{
    QVector<DbStat> out;
    if (!m_open)
        return out;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT ts,occupied,free_count,offline FROM stat ORDER BY id DESC LIMIT ?"));
    q.addBindValue(limit);
    if (!q.exec())
        return out;
    while (q.next()) {
        DbStat s;
        s.ts = q.value(0).toLongLong();
        s.occupied = q.value(1).toInt();
        s.freeCount = q.value(2).toInt();
        s.offline = q.value(3).toInt();
        out.append(s);
    }
    // 倒序取出，翻转成时间升序
    QVector<DbStat> asc;
    asc.reserve(out.size());
    for (int i = out.size() - 1; i >= 0; --i)
        asc.append(out.at(i));
    return asc;
}
