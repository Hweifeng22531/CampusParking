#ifndef SPOTMAPWIDGET_H
#define SPOTMAPWIDGET_H

#include <QWidget>
#include <QHash>
#include <QVector>
#include "spotinfo.h"

// 自绘的车位平面示意图：3 个区 × 8 个车位。
// 颜色：绿=空闲，红=占用，橙=预约，灰=离线；蓝色粗框=选中，虚线框=引导推荐。
class ParkingMapWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ParkingMapWidget(QWidget *parent = nullptr);

    void setSpots(const QVector<SpotInfo> &spots);
    void setSelected(const QString &id);
    void setRecommended(const QString &id);

    QSize minimumSizeHint() const override { return QSize(600, 400); }
    QSize sizeHint() const override { return QSize(760, 480); }

signals:
    void spotClicked(const QString &id);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QRectF spotRect(int areaIdx, int spotIdx) const;
    QRectF areaLabelRect(int areaIdx) const;

    QVector<SpotInfo> m_spots;
    QHash<QString, QRectF> m_hit;
    QString m_selected;
    QString m_recommended;
};

#endif // SPOTMAPWIDGET_H
