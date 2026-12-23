#include "spotmapwidget.h"
#include "parkingprotocol.h"

#include <QPainter>
#include <QMouseEvent>
#include <QFont>

ParkingMapWidget::ParkingMapWidget(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::PointingHandCursor);
}

void ParkingMapWidget::setSpots(const QVector<SpotInfo> &spots)
{
    m_spots = spots;
    update();
}

void ParkingMapWidget::setSelected(const QString &id)
{
    if (m_selected != id) {
        m_selected = id;
        update();
    }
}

void ParkingMapWidget::setRecommended(const QString &id)
{
    if (m_recommended != id) {
        m_recommended = id;
        update();
    }
}

QRectF ParkingMapWidget::spotRect(int areaIdx, int spotIdx) const
{
    const qreal left = 78.0, right = 16.0, top = 14.0, bottom = 44.0;
    const qreal gapX = 8.0;
    const qreal rowH = (height() - top - bottom) / 3.0;
    const qreal cellW = (width() - left - right - gapX * 7) / 8.0;
    const qreal cellH = rowH - 30.0;
    const qreal x = left + spotIdx * (cellW + gapX);
    const qreal y = top + areaIdx * rowH + 24.0;
    return QRectF(x, y, cellW, cellH);
}

QRectF ParkingMapWidget::areaLabelRect(int areaIdx) const
{
    const qreal rowH = (height() - 14.0 - 44.0) / 3.0;
    return QRectF(8.0, 14.0 + areaIdx * rowH + 24.0, 66.0, rowH - 30.0);
}

void ParkingMapWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#f7f9fb"));

    m_hit.clear();
    if (m_spots.size() < Parking::kAreas * Parking::kSpotsPerArea)
        return;

    for (int a = 0; a < Parking::kAreas; ++a) {
        const QString areaName = QString(QChar('A' + a)) + QStringLiteral(" 区");
        int freeN = 0, occN = 0, resN = 0, offN = 0;

        for (int i = 0; i < Parking::kSpotsPerArea; ++i) {
            const SpotInfo &s = m_spots.at(a * Parking::kSpotsPerArea + i);
            if (!s.online) ++offN;
            else if (s.state == QStringLiteral("free")) ++freeN;
            else if (s.state == QStringLiteral("occupied")) ++occN;
            else ++resN;

            const QRectF r = spotRect(a, i);
            m_hit.insert(s.id, r);

            QColor c;
            if (!s.online)                        c = QColor("#b2bec3");
            else if (s.state == QStringLiteral("free"))      c = QColor("#27ae60");
            else if (s.state == QStringLiteral("occupied"))  c = QColor("#e74c3c");
            else                                            c = QColor("#f39c12");

            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawRoundedRect(r, 6, 6);

            if (s.id == m_selected) {
                p.setPen(QPen(QColor("#2980b9"), 4));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(r.adjusted(2, 2, -2, -2), 6, 6);
            }
            if (s.id == m_recommended) {
                p.setPen(QPen(QColor("#0b4f8a"), 2.5, Qt::DashLine));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(r.adjusted(5, 5, -5, -5), 5, 5);
            }

            QFont f = p.font();
            f.setFamily(QStringLiteral("Microsoft YaHei"));
            f.setBold(true);
            f.setPixelSize(qMax(9, int(r.height() * 0.26)));
            p.setFont(f);
            p.setPen(Qt::white);
            p.drawText(r.adjusted(0, -r.height() * 0.08, 0, 0), Qt::AlignCenter, s.id);

            f.setBold(false);
            f.setPixelSize(qMax(8, int(r.height() * 0.17)));
            p.setFont(f);
            const QString stTxt = s.online ? Parking::stateText(s.state) : QStringLiteral("离线");
            p.drawText(r.adjusted(0, r.height() * 0.30, 0, 0), Qt::AlignCenter, stTxt);

            if (s.id == m_recommended) {
                f.setBold(true);
                f.setPixelSize(qMax(10, int(r.height() * 0.22)));
                p.setFont(f);
                p.setPen(QColor("#0b4f8a"));
                p.drawText(r.adjusted(0, 0, -4, -r.height() * 0.55), Qt::AlignRight | Qt::AlignTop,
                           QStringLiteral("★"));
            }
        }

        // 区域标题
        p.setPen(QColor("#1b3a4b"));
        QFont af = p.font();
        af.setFamily(QStringLiteral("Microsoft YaHei"));
        af.setBold(true);
        af.setPixelSize(15);
        p.setFont(af);
        p.drawText(areaLabelRect(a), Qt::AlignLeft | Qt::AlignTop, areaName);

        af.setBold(false);
        af.setPixelSize(11);
        p.setFont(af);
        p.setPen(QColor("#566573"));
        const QRectF lr = areaLabelRect(a);
        p.drawText(lr.adjusted(0, 24, 0, 0), Qt::AlignLeft | Qt::AlignTop,
                   QStringLiteral("空%1 占%2\n预%3 离%4").arg(freeN).arg(occN).arg(resN).arg(offN));
    }

    // 入口标记（在底部中间）
    QFont ef = p.font();
    ef.setFamily(QStringLiteral("Microsoft YaHei"));
    ef.setBold(true);
    ef.setPixelSize(13);
    p.setFont(ef);
    p.setPen(QColor("#34495e"));
    p.drawText(QRectF(0, height() - 34, width(), 26),
               Qt::AlignHCenter | Qt::AlignVCenter,
               QStringLiteral("▲ 入口（C 区一侧，按 C→B→A 顺序引导）"));
}

void ParkingMapWidget::mousePressEvent(QMouseEvent *event)
{
    const QPointF pos = event->position();
    for (auto it = m_hit.cbegin(); it != m_hit.cend(); ++it) {
        if (it.value().contains(pos)) {
            emit spotClicked(it.key());
            return;
        }
    }
    QWidget::mousePressEvent(event);
}
