#include "spottablemodel.h"
#include "parkingprotocol.h"

#include <QColor>
#include <QDateTime>

SpotTableModel::SpotTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void SpotTableModel::setSpots(const QVector<SpotInfo> &spots)
{
    beginResetModel();
    m_spots = spots;
    endResetModel();
}

int SpotTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_spots.size();
}

int SpotTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : 7;
}

QVariant SpotTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_spots.size())
        return QVariant();
    const SpotInfo &s = m_spots.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case 0: return s.id;
        case 1: return s.area;
        case 2: return s.online ? Parking::stateText(s.state) : QStringLiteral("离线");
        case 3: return s.online ? QStringLiteral("在线") : QStringLiteral("离线");
        case 4: return s.updatedAt > 0
                    ? QDateTime::fromMSecsSinceEpoch(s.updatedAt).toString(QStringLiteral("HH:mm:ss"))
                    : QStringLiteral("—");
        case 5: return (s.state == QStringLiteral("reserved") && s.reservedUntil > 0)
                    ? QDateTime::fromMSecsSinceEpoch(s.reservedUntil).toString(QStringLiteral("HH:mm:ss"))
                    : QStringLiteral("—");
        case 6: return s.lastSeq;
        }
    } else if (role == Qt::TextAlignmentRole) {
        return int(Qt::AlignCenter);
    } else if (role == Qt::ForegroundRole) {
        if (!s.online)                                return QColor("#7f8c8d");
        if (s.state == QStringLiteral("occupied"))    return QColor("#c0392b");
        if (s.state == QStringLiteral("free"))        return QColor("#1e8449");
        if (s.state == QStringLiteral("reserved"))    return QColor("#b9770e");
    }
    return QVariant();
}

QVariant SpotTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal)
        return QAbstractTableModel::headerData(section, orientation, role);
    switch (section) {
    case 0: return QStringLiteral("车位");
    case 1: return QStringLiteral("区域");
    case 2: return QStringLiteral("状态");
    case 3: return QStringLiteral("节点");
    case 4: return QStringLiteral("最后更新");
    case 5: return QStringLiteral("预约截止");
    case 6: return QStringLiteral("最近序号");
    }
    return QVariant();
}

SpotFilterProxy::SpotFilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

void SpotFilterProxy::setAreaFilter(const QString &area)
{
    if (m_area == area)
        return;
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();               // Qt 6.10+ 新 API，替代已弃用的 invalidateFilter()
    m_area = area;
    endFilterChange();
#else
    m_area = area;
    invalidateFilter();
#endif
}

void SpotFilterProxy::setStateFilter(const QString &state)
{
    if (m_state == state)
        return;
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    m_state = state;
    endFilterChange();
#else
    m_state = state;
    invalidateFilter();
#endif
}

bool SpotFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex idIdx = sourceModel()->index(sourceRow, 0, sourceParent);
    const QString id = idIdx.data(Qt::DisplayRole).toString();
    if (m_area != QStringLiteral("全部") && Parking::areaOf(id) != m_area)
        return false;
    if (m_state != QStringLiteral("全部")) {
        const QString st = sourceModel()->index(sourceRow, 2, sourceParent)
                               .data(Qt::DisplayRole).toString();
        if (st != m_state)
            return false;
    }
    return true;
}
