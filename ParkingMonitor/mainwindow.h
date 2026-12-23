#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QHash>
#include <QJsonObject>
#include "spotinfo.h"

class ParkingServer;
class ParkingMapWidget;
class SpotTableModel;
class SpotFilterProxy;
class Database;

class QLabel;
class QSpinBox;
class QPushButton;
class QTableView;
class QComboBox;
class QTableWidget;
class QPlainTextEdit;
class QTimer;
class QLineSeries;
class QDateTimeAxis;
class QValueAxis;
class QChartView;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onJsonReceived(const QJsonObject &doc);
    void onLogMessage(const QString &msg);
    void onClientCountChanged(int n);
    void onSpotClicked(const QString &id);
    void onReserveClicked();
    void onAckAlarm();
    void onFilterChanged();
    void onTick();
    void onSample();

private:
    void buildUi();
    void initDatabase();
    void initChart();
    void applyTelemetry(const QJsonObject &doc);
    void applyHeartbeat(const QJsonObject &doc);
    void applyAck(const QJsonObject &doc);

    int indexOfSpot(const QString &id) const;
    SpotInfo *spot(const QString &id);
    void refreshAll();
    void refreshStats();
    void refreshDetail();
    void refreshGuide();
    void addEventRow(qint64 ts, const QString &spotId, const QString &oldState,
                     const QString &newState, const QString &source);
    void addEvent(const SpotInfo &s, const QString &oldState, const QString &newState,
                  const QString &source);
    void raiseAlarm(const QString &spotId, const QString &kind, const QString &message);
    void log(const QString &line);

    ParkingServer *m_server = nullptr;
    Database *m_db = nullptr;

    QVector<SpotInfo> m_spots;          // 与 Parking::allSpotIds() 顺序一致
    QString m_selectedId;
    QString m_recommendedId;
    qint64 m_lastUpdated = 0;
    int m_cmdSeq = 1;

    struct Pending { QString spot; QString command; };
    QHash<int, Pending> m_pending;

    // 总览页
    ParkingMapWidget *m_map = nullptr;
    QLabel *m_lblStats = nullptr;
    QLabel *m_lblUpdated = nullptr;
    QLabel *m_lblGuide = nullptr;
    QLabel *m_lblDetail = nullptr;
    QSpinBox *m_spinMinutes = nullptr;
    QPushButton *m_btnReserve = nullptr;

    // 车位列表页
    SpotTableModel *m_model = nullptr;
    SpotFilterProxy *m_proxy = nullptr;
    QTableView *m_table = nullptr;
    QComboBox *m_areaFilter = nullptr;
    QComboBox *m_stateFilter = nullptr;

    // 告警页
    QTableWidget *m_alarmTable = nullptr;
    QVector<qint64> m_alarmIds;
    QVector<bool> m_alarmAcked;

    // 历史与统计页
    QChartView *m_chartView = nullptr;
    QLineSeries *m_rateSeries = nullptr;
    QDateTimeAxis *m_axisX = nullptr;
    QValueAxis *m_axisY = nullptr;
    QTableWidget *m_eventTable = nullptr;

    // 通信日志页
    QPlainTextEdit *m_logView = nullptr;

    QLabel *m_statusLabel = nullptr;
    QTimer *m_tickTimer = nullptr;
    QTimer *m_sampleTimer = nullptr;
};

#endif // MAINWINDOW_H
