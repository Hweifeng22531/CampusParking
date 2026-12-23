#ifndef SPOTINFO_H
#define SPOTINFO_H

#include <QString>

// 一个车位的运行时状态（由 ParkingMonitor 维护）
struct SpotInfo {
    QString id;                    // "A-01"
    QString area;                  // "A"
    QString state = QStringLiteral("free");   // free / occupied / reserved
    bool    online = false;
    qint64  updatedAt = 0;         // 最近一次收到该节点消息的时间（epoch ms）
    qint64  occupiedSince = 0;     // 进入 occupied 的时间
    qint64  reservedUntil = 0;     // 预约截止时间
    int     lastSeq = 0;           // 最近处理的消息序号（去重用）
    bool    offlineAlarmed = false;
    bool    overstayAlarmed = false;
};

#endif // SPOTINFO_H
