#ifndef PARKINGPROTOCOL_H
#define PARKINGPROTOCOL_H

#include <QString>
#include <QStringList>
#include <QDateTime>

// 校园停车位状态监测与引导系统 —— 公共协议常量与工具
// 模拟器（ParkingSimulator）和监测端（ParkingMonitor）都包含本头文件，保证协议一致。
namespace Parking {

constexpr quint16 kPort         = 2026;   // TCP 端口
constexpr int     kAreas        = 3;      // A / B / C 三个区
constexpr int     kSpotsPerArea = 8;      // 每区 8 个车位，共 24 个
constexpr int     kHeartbeatMs   = 5000;  // 模拟节点心跳间隔
constexpr int     kOfflineMs     = 15000; // 超过该时间没收到任何消息 → 判离线
constexpr qint64  kOverstayMs    = 60000; // 占用超过该时间 → 异常占用告警（演示阈值 60 秒）

inline QStringList allSpotIds()
{
    QStringList ids;
    const QChar areas[3] = { QLatin1Char('A'), QLatin1Char('B'), QLatin1Char('C') };
    for (const QChar &a : areas) {
        for (int i = 1; i <= kSpotsPerArea; ++i) {
            ids << (QString(a) + QLatin1Char('-') + QString::number(i).rightJustified(2, QLatin1Char('0')));
        }
    }
    return ids;
}

inline QString areaOf(const QString &spotId) { return spotId.left(1); }

inline bool isValidState(const QString &state)
{
    return state == QStringLiteral("free")
        || state == QStringLiteral("occupied")
        || state == QStringLiteral("reserved");
}

inline QString stateText(const QString &state)
{
    if (state == QStringLiteral("free"))     return QStringLiteral("空闲");
    if (state == QStringLiteral("occupied")) return QStringLiteral("占用");
    if (state == QStringLiteral("reserved")) return QStringLiteral("预约");
    return QStringLiteral("未知");
}

inline qint64 nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

} // namespace Parking

#endif // PARKINGPROTOCOL_H
