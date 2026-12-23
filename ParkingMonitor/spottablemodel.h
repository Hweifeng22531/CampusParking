#ifndef SPOTTABLEMODEL_H
#define SPOTTABLEMODEL_H

#include <QAbstractTableModel>
#include <QSortFilterProxyModel>
#include <QVector>
#include "spotinfo.h"

// Model/View 的 Model：把 24 个车位状态提供给 QTableView
class SpotTableModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    explicit SpotTableModel(QObject *parent = nullptr);

    void setSpots(const QVector<SpotInfo> &spots);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

private:
    QVector<SpotInfo> m_spots;
};

// 代理模型：按区域 / 状态过滤
class SpotFilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit SpotFilterProxy(QObject *parent = nullptr);

    void setAreaFilter(const QString &area);     // "全部" / "A" / "B" / "C"
    void setStateFilter(const QString &state);   // "全部" / "空闲" / "占用" / "预约" / "离线"

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_area = QStringLiteral("全部");
    QString m_state = QStringLiteral("全部");
};

#endif // SPOTTABLEMODEL_H
