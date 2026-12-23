#include "mainwindow.h"
#include "parkingserver.h"
#include "database.h"
#include "spotmapwidget.h"
#include "spottablemodel.h"
#include "parkingprotocol.h"

#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>

#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>
#include <QTableView>
#include <QHeaderView>
#include <QComboBox>
#include <QTableWidget>
#include <QPlainTextEdit>
#include <QTimer>
#include <QDateTime>
#include <QMessageBox>
#include <QStatusBar>
#include <QColor>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("校园停车位状态监测与引导系统"));
    resize(1200, 780);

    for (const QString &id : Parking::allSpotIds()) {
        SpotInfo s;
        s.id = id;
        s.area = Parking::areaOf(id);
        m_spots.append(s);
    }

    buildUi();
    initDatabase();
    initChart();

    m_server = new ParkingServer(this);
    connect(m_server, &ParkingServer::jsonReceived, this, &MainWindow::onJsonReceived);
    connect(m_server, &ParkingServer::logMessage, this, &MainWindow::onLogMessage);
    connect(m_server, &ParkingServer::clientCountChanged, this, &MainWindow::onClientCountChanged);

    if (m_server->listen(QHostAddress::Any, Parking::kPort)) {
        log(QStringLiteral("监测端已启动，监听端口 %1，等待模拟器连接…").arg(Parking::kPort));
    } else {
        log(QStringLiteral("监听端口 %1 失败：%2").arg(Parking::kPort).arg(m_server->errorString()));
        QMessageBox::warning(this, QStringLiteral("监听失败"),
                             QStringLiteral("无法监听端口 %1：%2").arg(Parking::kPort).arg(m_server->errorString()));
    }

    m_tickTimer = new QTimer(this);
    connect(m_tickTimer, &QTimer::timeout, this, &MainWindow::onTick);
    m_tickTimer->start(1000);

    m_sampleTimer = new QTimer(this);
    connect(m_sampleTimer, &QTimer::timeout, this, &MainWindow::onSample);
    m_sampleTimer->start(3000);

    onClientCountChanged(0);
    refreshAll();
}

MainWindow::~MainWindow()
{
    if (m_tickTimer) m_tickTimer->stop();
    if (m_sampleTimer) m_sampleTimer->stop();
    if (m_server) {
        // 析构过程中 stopServer() 会 emit clientCountChanged，此时不能再回调已经进入析构的本对象
        m_server->disconnect(this);
        m_server->stopServer();
    }
    if (m_db) { m_db->close(); delete m_db; m_db = nullptr; }
}

// =====================================================================
//  界面搭建（全部用代码写布局，不依赖 .ui 文件）
// =====================================================================
void MainWindow::buildUi()
{
    auto *tabs = new QTabWidget(this);
    setCentralWidget(tabs);

    // ---------------- Tab 1：总览 ----------------
    auto *overview = new QWidget;
    auto *ov = new QVBoxLayout(overview);

    auto *statsRow = new QHBoxLayout;
    m_lblStats = new QLabel(QStringLiteral("总车位 24"));
    m_lblStats->setStyleSheet(QStringLiteral("font-size:18px;font-weight:bold;color:#1b3a4b;"));
    m_lblUpdated = new QLabel(QStringLiteral("尚未收到数据"));
    m_lblUpdated->setStyleSheet(QStringLiteral("color:#566573;"));
    statsRow->addWidget(m_lblStats);
    statsRow->addStretch();
    statsRow->addWidget(m_lblUpdated);
    ov->addLayout(statsRow);

    auto *mid = new QHBoxLayout;
    m_map = new ParkingMapWidget;
    mid->addWidget(m_map, 1);

    auto *rightWrap = new QWidget;
    rightWrap->setFixedWidth(330);
    auto *right = new QVBoxLayout(rightWrap);
    right->setContentsMargins(0, 0, 0, 0);

    auto *guideTitle = new QLabel(QStringLiteral("引导信息"));
    guideTitle->setStyleSheet(QStringLiteral("font-weight:bold;font-size:14px;"));
    m_lblGuide = new QLabel(QStringLiteral("等待模拟器上报数据…"));
    m_lblGuide->setWordWrap(true);
    m_lblGuide->setMinimumHeight(62);
    m_lblGuide->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_lblGuide->setStyleSheet(QStringLiteral(
        "background:#eaf4ff;border:1px solid #a9cdf5;border-radius:4px;padding:8px;font-size:13px;color:#154360;"));

    auto *legend = new QLabel(QStringLiteral(
        "图例：<span style='color:#27ae60'>■ 空闲</span>　<span style='color:#e74c3c'>■ 占用</span><br>"
        "　　　<span style='color:#f39c12'>■ 预约</span>　<span style='color:#b2bec3'>■ 离线</span>"));
    legend->setStyleSheet(QStringLiteral("font-size:12px;"));

    auto *detTitle = new QLabel(QStringLiteral("车位详情"));
    detTitle->setStyleSheet(QStringLiteral("font-weight:bold;font-size:14px;"));
    m_lblDetail = new QLabel(QStringLiteral("点击平面图中的车位查看详情"));
    m_lblDetail->setWordWrap(true);
    m_lblDetail->setMinimumHeight(128);
    m_lblDetail->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_lblDetail->setStyleSheet(QStringLiteral("border:1px solid #ccc;border-radius:4px;padding:8px;background:#fafafa;"));

    auto *resRow = new QHBoxLayout;
    m_spinMinutes = new QSpinBox;
    m_spinMinutes->setRange(1, 60);
    m_spinMinutes->setValue(5);
    m_spinMinutes->setSuffix(QStringLiteral(" 分钟"));
    m_btnReserve = new QPushButton(QStringLiteral("预约该车位"));
    m_btnReserve->setEnabled(false);
    resRow->addWidget(new QLabel(QStringLiteral("预约时长")));
    resRow->addWidget(m_spinMinutes);
    resRow->addWidget(m_btnReserve);

    right->addWidget(guideTitle);
    right->addWidget(m_lblGuide);
    right->addSpacing(4);
    right->addWidget(legend);
    right->addSpacing(8);
    right->addWidget(detTitle);
    right->addWidget(m_lblDetail);
    right->addLayout(resRow);
    right->addStretch();

    mid->addWidget(rightWrap);
    ov->addLayout(mid, 1);
    tabs->addTab(overview, QStringLiteral("总览"));

    connect(m_map, &ParkingMapWidget::spotClicked, this, &MainWindow::onSpotClicked);
    connect(m_btnReserve, &QPushButton::clicked, this, &MainWindow::onReserveClicked);

    // ---------------- Tab 2：车位列表 ----------------
    auto *listPage = new QWidget;
    auto *lv = new QVBoxLayout(listPage);
    auto *filterRow = new QHBoxLayout;
    m_areaFilter = new QComboBox;
    m_areaFilter->addItems({ QStringLiteral("全部"), QStringLiteral("A"),
                             QStringLiteral("B"), QStringLiteral("C") });
    m_stateFilter = new QComboBox;
    m_stateFilter->addItems({ QStringLiteral("全部"), QStringLiteral("空闲"), QStringLiteral("占用"),
                              QStringLiteral("预约"), QStringLiteral("离线") });
    filterRow->addWidget(new QLabel(QStringLiteral("区域：")));
    filterRow->addWidget(m_areaFilter);
    filterRow->addSpacing(12);
    filterRow->addWidget(new QLabel(QStringLiteral("状态：")));
    filterRow->addWidget(m_stateFilter);
    filterRow->addStretch();
    lv->addLayout(filterRow);

    m_model = new SpotTableModel(this);
    m_proxy = new SpotFilterProxy(this);
    m_proxy->setSourceModel(m_model);
    m_table = new QTableView;
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->hide();
    m_table->setColumnWidth(0, 70);
    lv->addWidget(m_table, 1);
    tabs->addTab(listPage, QStringLiteral("车位列表"));

    connect(m_areaFilter, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MainWindow::onFilterChanged);
    connect(m_stateFilter, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MainWindow::onFilterChanged);

    // ---------------- Tab 3：告警 ----------------
    auto *alarmPage = new QWidget;
    auto *av = new QVBoxLayout(alarmPage);
    auto *alarmHead = new QHBoxLayout;
    alarmHead->addWidget(new QLabel(QStringLiteral("告警列表（传感器离线 / 超时占用）")));
    alarmHead->addStretch();
    auto *btnAck = new QPushButton(QStringLiteral("确认选中告警"));
    alarmHead->addWidget(btnAck);
    av->addLayout(alarmHead);

    m_alarmTable = new QTableWidget(0, 5);
    m_alarmTable->setHorizontalHeaderLabels({ QStringLiteral("时间"), QStringLiteral("车位"),
                                              QStringLiteral("类型"), QStringLiteral("说明"),
                                              QStringLiteral("状态") });
    m_alarmTable->horizontalHeader()->setStretchLastSection(true);
    m_alarmTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_alarmTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_alarmTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_alarmTable->setColumnWidth(0, 80);
    m_alarmTable->setColumnWidth(1, 60);
    m_alarmTable->setColumnWidth(2, 90);
    m_alarmTable->setColumnWidth(3, 320);
    av->addWidget(m_alarmTable, 1);
    tabs->addTab(alarmPage, QStringLiteral("告警"));

    connect(btnAck, &QPushButton::clicked, this, &MainWindow::onAckAlarm);

    // ---------------- Tab 4：历史与统计 ----------------
    auto *histPage = new QWidget;
    auto *hv = new QVBoxLayout(histPage);

    m_rateSeries = new QLineSeries;
    m_rateSeries->setName(QStringLiteral("占用率 %"));
    auto *chart = new QChart;
    chart->addSeries(m_rateSeries);
    chart->setTitle(QStringLiteral("车位占用率趋势（每 3 秒采样一次）"));
    chart->legend()->hide();
    m_axisX = new QDateTimeAxis;
    m_axisX->setFormat(QStringLiteral("HH:mm:ss"));
    m_axisX->setTickCount(5);
    m_axisX->setTitleText(QStringLiteral("时间"));
    m_axisY = new QValueAxis;
    m_axisY->setRange(0, 100);
    m_axisY->setTitleText(QStringLiteral("占用率 (%)"));
    chart->addAxis(m_axisX, Qt::AlignBottom);
    chart->addAxis(m_axisY, Qt::AlignLeft);
    m_rateSeries->attachAxis(m_axisX);
    m_rateSeries->attachAxis(m_axisY);
    chart->setAnimationOptions(QChart::NoAnimation);
    m_chartView = new QChartView(chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(260);
    hv->addWidget(m_chartView, 2);

    hv->addWidget(new QLabel(QStringLiteral("最近的状态变更事件（来自 SQLite event 表）")));
    m_eventTable = new QTableWidget(0, 5);
    m_eventTable->setHorizontalHeaderLabels({ QStringLiteral("时间"), QStringLiteral("车位"),
                                              QStringLiteral("原状态"), QStringLiteral("新状态"),
                                              QStringLiteral("来源") });
    m_eventTable->horizontalHeader()->setStretchLastSection(true);
    m_eventTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_eventTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_eventTable->setColumnWidth(0, 80);
    m_eventTable->setColumnWidth(1, 70);
    m_eventTable->setColumnWidth(2, 80);
    m_eventTable->setColumnWidth(3, 80);
    hv->addWidget(m_eventTable, 1);
    tabs->addTab(histPage, QStringLiteral("历史与统计"));

    // ---------------- Tab 5：通信日志 ----------------
    auto *logPage = new QWidget;
    auto *lgv = new QVBoxLayout(logPage);
    m_logView = new QPlainTextEdit;
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(3000);
    m_logView->setStyleSheet(QStringLiteral("font-family:Consolas,'Microsoft YaHei';font-size:12px;"));
    lgv->addWidget(m_logView);
    tabs->addTab(logPage, QStringLiteral("通信日志"));

    m_statusLabel = new QLabel;
    statusBar()->addWidget(m_statusLabel, 1);
}

// =====================================================================
//  数据库 / 图表初始化
// =====================================================================
void MainWindow::initDatabase()
{
    m_db = new Database;
    if (!m_db->open(QStringLiteral("parking.db"))) {
        QMessageBox::warning(this, QStringLiteral("数据库"),
                             QStringLiteral("无法打开 parking.db，本次运行的数据将不会保存"));
        return;
    }

    // 恢复上一次关闭时的车位状态（此时设备还没连上，统一显示离线）
    const QVector<SpotInfo> saved = m_db->loadSpots();
    for (const SpotInfo &s : saved) {
        const int i = indexOfSpot(s.id);
        if (i < 0)
            continue;
        SpotInfo t = s;
        t.online = false;
        t.offlineAlarmed = false;
        t.overstayAlarmed = false;
        if (t.state == QStringLiteral("reserved")) {
            t.state = QStringLiteral("free");
            t.reservedUntil = 0;
        }
        m_spots[i] = t;
    }

    const QVector<DbEvent> evs = m_db->recentEvents(200);
    for (const DbEvent &e : evs)
        addEventRow(e.ts, e.spot, e.oldState, e.newState, e.source);
}

void MainWindow::initChart()
{
    if (!m_db)
        return;
    const QVector<DbStat> stats = m_db->recentStats(80);
    for (const DbStat &st : stats) {
        const int online = m_spots.size() - st.offline;
        const double rate = online > 0 ? 100.0 * st.occupied / online : 0.0;
        m_rateSeries->append(static_cast<qreal>(st.ts), rate);
    }
    if (m_rateSeries->count() > 0) {
        const qint64 first = static_cast<qint64>(m_rateSeries->at(0).x());
        const qint64 last = static_cast<qint64>(m_rateSeries->at(m_rateSeries->count() - 1).x());
        m_axisX->setRange(QDateTime::fromMSecsSinceEpoch(first),
                          QDateTime::fromMSecsSinceEpoch(qMax(last, first + 1000)));
    }
}

// =====================================================================
//  工具
// =====================================================================
int MainWindow::indexOfSpot(const QString &id) const
{
    for (int i = 0; i < m_spots.size(); ++i) {
        if (m_spots.at(i).id == id)
            return i;
    }
    return -1;
}

SpotInfo *MainWindow::spot(const QString &id)
{
    const int i = indexOfSpot(id);
    return i < 0 ? nullptr : &m_spots[i];
}

void MainWindow::log(const QString &line)
{
    qInfo().noquote() << line;
    if (!m_logView)
        return;
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_logView->appendPlainText(QStringLiteral("[%1] %2").arg(ts, line));
}

void MainWindow::onLogMessage(const QString &msg)
{
    log(msg);
}

void MainWindow::onClientCountChanged(int n)
{
    m_statusLabel->setText(QStringLiteral("监听端口 %1 ｜ 已连接设备端：%2 个 ｜ 车位 %3 个 ｜ 数据文件 parking.db")
                               .arg(Parking::kPort).arg(n).arg(m_spots.size()));
}

// =====================================================================
//  协议处理
// =====================================================================
void MainWindow::onJsonReceived(const QJsonObject &doc)
{
    const QString type = doc.value(QStringLiteral("msg_type")).toString();
    if (type == QStringLiteral("telemetry"))
        applyTelemetry(doc);
    else if (type == QStringLiteral("heartbeat"))
        applyHeartbeat(doc);
    else if (type == QStringLiteral("ack"))
        applyAck(doc);
    else
        log(QStringLiteral("未知消息类型，已忽略：") + type);
}

void MainWindow::applyTelemetry(const QJsonObject &doc)
{
    const QString id = doc.value(QStringLiteral("device_id")).toString();
    const int idx = indexOfSpot(id);
    if (idx < 0) {
        log(QStringLiteral("非法设备编号，已忽略：%1").arg(id));
        return;
    }

    SpotInfo &s = m_spots[idx];
    const int seq = doc.value(QStringLiteral("seq")).toInt(-1);
    if (seq <= s.lastSeq) {
        log(QStringLiteral("重复或过期序号 seq=%1（%2），已忽略").arg(seq).arg(id));
        return;
    }

    const QJsonObject payload = doc.value(QStringLiteral("payload")).toObject();
    const QString st = payload.value(QStringLiteral("state")).toString();
    if (!Parking::isValidState(st)) {
        log(QStringLiteral("非法状态值：%1（%2），已忽略").arg(st, id));
        return;
    }

    const bool wasOnline = s.online;
    const QString oldState = s.state;
    const qint64 now = Parking::nowMs();

    s.lastSeq = seq;
    s.online = true;
    s.updatedAt = now;
    s.offlineAlarmed = false;

    if (st != oldState) {
        s.state = st;
        s.overstayAlarmed = false;
        if (st == QStringLiteral("occupied")) {
            s.occupiedSince = now;
        } else {
            s.occupiedSince = 0;
        }
        if (st == QStringLiteral("reserved"))
            s.reservedUntil = static_cast<qint64>(payload.value(QStringLiteral("until")).toDouble(0));
        else
            s.reservedUntil = 0;

        addEvent(s, oldState, st, QStringLiteral("telemetry"));
    } else if (st == QStringLiteral("reserved")) {
        s.reservedUntil = static_cast<qint64>(payload.value(QStringLiteral("until")).toDouble(0));
    }

    if (!wasOnline)
        log(QStringLiteral("车位节点 %1 恢复在线").arg(id));

    m_lastUpdated = now;
    m_db->saveSpot(s);
    refreshAll();
}

void MainWindow::applyHeartbeat(const QJsonObject &doc)
{
    const QString id = doc.value(QStringLiteral("device_id")).toString();
    const int idx = indexOfSpot(id);
    if (idx < 0) {
        log(QStringLiteral("非法设备编号（heartbeat），已忽略：%1").arg(id));
        return;
    }

    SpotInfo &s = m_spots[idx];
    const int seq = doc.value(QStringLiteral("seq")).toInt(-1);
    if (seq <= s.lastSeq) {
        log(QStringLiteral("重复或过期心跳 seq=%1（%2），已忽略").arg(seq).arg(id));
        return;
    }

    const bool wasOnline = s.online;
    s.lastSeq = seq;
    s.online = true;
    s.updatedAt = Parking::nowMs();
    s.offlineAlarmed = false;

    if (!wasOnline)
        log(QStringLiteral("车位节点 %1 恢复在线").arg(id));

    m_lastUpdated = s.updatedAt;
    m_db->saveSpot(s);
    refreshAll();
}

void MainWindow::applyAck(const QJsonObject &doc)
{
    const int seq = doc.value(QStringLiteral("seq")).toInt(-1);
    const bool ok = doc.value(QStringLiteral("ok")).toBool();
    const QString err = doc.value(QStringLiteral("error")).toString();
    QString spotId = doc.value(QStringLiteral("device_id")).toString();
    if (m_pending.contains(seq))
        spotId = m_pending.value(seq).spot;

    m_db->updateCommand(seq, ok ? QStringLiteral("成功") : QStringLiteral("失败"), err);
    log(QStringLiteral("收到应答 ack：seq=%1 %2 %3")
            .arg(seq).arg(ok ? QStringLiteral("成功") : QStringLiteral("失败"), err));
    if (!ok)
        QMessageBox::warning(this, QStringLiteral("命令执行失败"), err);
    m_pending.remove(seq);
}

// =====================================================================
//  状态刷新
// =====================================================================
void MainWindow::refreshAll()
{
    m_map->setSpots(m_spots);
    m_model->setSpots(m_spots);
    refreshStats();
    refreshGuide();
    refreshDetail();
}

void MainWindow::refreshStats()
{
    int occupied = 0, freeN = 0, reserved = 0, offline = 0;
    for (const SpotInfo &s : m_spots) {
        if (!s.online) { ++offline; continue; }
        if (s.state == QStringLiteral("occupied")) ++occupied;
        else if (s.state == QStringLiteral("free")) ++freeN;
        else ++reserved;
    }
    m_lblStats->setText(QStringLiteral("总车位 %1 ｜ 占用 %2 ｜ 空闲 %3 ｜ 预约 %4 ｜ 离线 %5")
                            .arg(m_spots.size()).arg(occupied).arg(freeN).arg(reserved).arg(offline));
    m_lblUpdated->setText(m_lastUpdated > 0
        ? QStringLiteral("最后更新 %1").arg(QDateTime::fromMSecsSinceEpoch(m_lastUpdated).toString(QStringLiteral("HH:mm:ss")))
        : QStringLiteral("尚未收到数据"));
}

void MainWindow::refreshGuide()
{
    // 入口在 C 区一侧：按 C→B→A、区内编号小的优先
    QString rec;
    int freeN = 0, occupied = 0;
    for (const SpotInfo &s : m_spots) {
        if (s.online && s.state == QStringLiteral("free")) ++freeN;
        if (s.online && s.state == QStringLiteral("occupied")) ++occupied;
    }
    for (int a = Parking::kAreas - 1; a >= 0 && rec.isEmpty(); --a) {
        for (int i = 0; i < Parking::kSpotsPerArea; ++i) {
            const SpotInfo &s = m_spots.at(a * Parking::kSpotsPerArea + i);
            if (s.online && s.state == QStringLiteral("free")) {
                rec = s.id;
                break;
            }
        }
    }

    m_recommendedId = rec;
    if (rec.isEmpty()) {
        m_lblGuide->setText(QStringLiteral("当前没有可用空位，请稍候或听从现场引导。"));
    } else {
        m_lblGuide->setText(QStringLiteral("推荐车位：%1（入口最近的可用空位）\n当前空闲 %2 个，占用 %3 个。")
                                .arg(rec).arg(freeN).arg(occupied));
    }
    m_map->setRecommended(m_recommendedId);
}

void MainWindow::refreshDetail()
{
    SpotInfo *s = m_selectedId.isEmpty() ? nullptr : spot(m_selectedId);
    if (!s) {
        m_lblDetail->setText(QStringLiteral("点击平面图中的车位查看详情"));
        m_btnReserve->setEnabled(false);
        return;
    }

    QString text = QStringLiteral("车位：%1　　区域：%2 区\n状态：%3　　节点：%4\n最后更新：%5\n最近序号：%6")
                       .arg(s->id, s->area,
                            s->online ? Parking::stateText(s->state) : QStringLiteral("离线"),
                            s->online ? QStringLiteral("在线") : QStringLiteral("离线"),
                            s->updatedAt > 0 ? QDateTime::fromMSecsSinceEpoch(s->updatedAt).toString(QStringLiteral("HH:mm:ss")) : QStringLiteral("—"))
                       .arg(s->lastSeq);
    if (s->state == QStringLiteral("reserved") && s->reservedUntil > 0)
        text += QStringLiteral("\n预约截止：%1")
                    .arg(QDateTime::fromMSecsSinceEpoch(s->reservedUntil).toString(QStringLiteral("HH:mm:ss")));
    if (s->state == QStringLiteral("occupied") && s->occupiedSince > 0)
        text += QStringLiteral("\n已占用：%1 秒").arg((Parking::nowMs() - s->occupiedSince) / 1000);
    m_lblDetail->setText(text);

    m_btnReserve->setEnabled(s->online && s->state == QStringLiteral("free"));
    m_map->setSelected(m_selectedId);
}

// =====================================================================
//  交互
// =====================================================================
void MainWindow::onSpotClicked(const QString &id)
{
    m_selectedId = id;
    refreshDetail();
}

void MainWindow::onReserveClicked()
{
    SpotInfo *s = spot(m_selectedId);
    if (!s)
        return;
    if (!s->online) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("该车位节点离线，不能预约"));
        return;
    }
    if (s->state != QStringLiteral("free")) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("只有空闲车位才能预约"));
        return;
    }

    const int minutes = m_spinMinutes->value();
    QJsonObject params;
    params[QStringLiteral("minutes")] = minutes;
    QJsonObject cmd;
    cmd[QStringLiteral("msg_type")]  = QStringLiteral("command");
    cmd[QStringLiteral("device_id")] = m_selectedId;
    cmd[QStringLiteral("command")]   = QStringLiteral("reserve");
    cmd[QStringLiteral("seq")]       = m_cmdSeq;
    cmd[QStringLiteral("timestamp")] = static_cast<double>(Parking::nowMs());
    cmd[QStringLiteral("params")]    = params;

    m_pending.insert(m_cmdSeq, Pending{ m_selectedId, QStringLiteral("reserve") });
    m_db->addCommand(Parking::nowMs(), m_selectedId, QStringLiteral("reserve"), m_cmdSeq,
                     QStringLiteral("已发送"), QString());
    log(QStringLiteral("→ 发送命令 reserve %1，%2 分钟，seq=%3").arg(m_selectedId).arg(minutes).arg(m_cmdSeq));
    m_server->sendToAll(cmd);
    ++m_cmdSeq;
}

void MainWindow::onAckAlarm()
{
    const int row = m_alarmTable->currentRow();
    if (row < 0 || row >= m_alarmAcked.size())
        return;
    if (m_alarmAcked.at(row))
        return;
    m_alarmAcked[row] = true;
    if (QTableWidgetItem *item = m_alarmTable->item(row, 4))
        item->setText(QStringLiteral("已确认"));
    if (row < m_alarmIds.size())
        m_db->ackAlarm(m_alarmIds.at(row));
    log(QStringLiteral("已确认告警：%1").arg(m_alarmTable->item(row, 1) ? m_alarmTable->item(row, 1)->text() : QString()));
}

void MainWindow::onFilterChanged()
{
    m_proxy->setAreaFilter(m_areaFilter->currentText());
    m_proxy->setStateFilter(m_stateFilter->currentText());
}

void MainWindow::onTick()
{
    const qint64 now = Parking::nowMs();
    bool changed = false;

    for (SpotInfo &s : m_spots) {
        // 心跳超时 → 离线
        if (s.online && now - s.updatedAt > Parking::kOfflineMs) {
            s.online = false;
            changed = true;
            log(QStringLiteral("车位节点 %1 超过 %2 秒未上报，判定离线")
                    .arg(s.id).arg(Parking::kOfflineMs / 1000));
            addEvent(s, s.state, QStringLiteral("offline"), QStringLiteral("timeout"));
            if (!s.offlineAlarmed) {
                s.offlineAlarmed = true;
                raiseAlarm(s.id, QStringLiteral("offline"),
                           QStringLiteral("传感器 %1 离线（超过 %2 秒未上报）")
                               .arg(s.id).arg(Parking::kOfflineMs / 1000));
            }
            m_db->saveSpot(s);
        }

        // 占用超时 → 异常占用告警
        if (s.online && s.state == QStringLiteral("occupied") && s.occupiedSince > 0
            && !s.overstayAlarmed && now - s.occupiedSince > Parking::kOverstayMs) {
            s.overstayAlarmed = true;
            raiseAlarm(s.id, QStringLiteral("overstay"),
                       QStringLiteral("车位 %1 连续占用超过 %2 秒，疑似超时占用")
                           .arg(s.id).arg(Parking::kOverstayMs / 1000));
        }
    }

    if (changed)
        refreshAll();
}

void MainWindow::onSample()
{
    int occupied = 0, freeN = 0, offline = 0;
    for (const SpotInfo &s : m_spots) {
        if (!s.online) { ++offline; continue; }
        if (s.state == QStringLiteral("occupied")) ++occupied;
        else if (s.state == QStringLiteral("free")) ++freeN;
    }
    const int online = m_spots.size() - offline;
    const double rate = online > 0 ? 100.0 * occupied / online : 0.0;
    const qint64 now = Parking::nowMs();

    m_rateSeries->append(static_cast<qreal>(now), rate);
    m_axisY->setRange(0, 100);
    const qint64 first = m_rateSeries->count() > 1
                             ? static_cast<qint64>(m_rateSeries->at(0).x()) : now - 60000;
    m_axisX->setRange(QDateTime::fromMSecsSinceEpoch(first), QDateTime::fromMSecsSinceEpoch(now));
    while (m_rateSeries->count() > 400)
        m_rateSeries->removePoints(0, 1);

    m_db->addStat(now, occupied, freeN, offline);
}

// =====================================================================
//  事件 / 告警
// =====================================================================
void MainWindow::addEventRow(qint64 ts, const QString &spotId, const QString &oldState,
                             const QString &newState, const QString &source)
{
    auto label = [](const QString &st) -> QString {
        if (st == QStringLiteral("offline")) return QStringLiteral("离线");
        if (st.isEmpty() || st == QStringLiteral("—")) return QStringLiteral("—");
        return Parking::stateText(st);
    };

    m_eventTable->insertRow(0);
    m_eventTable->setItem(0, 0, new QTableWidgetItem(QDateTime::fromMSecsSinceEpoch(ts).toString(QStringLiteral("HH:mm:ss"))));
    m_eventTable->setItem(0, 1, new QTableWidgetItem(spotId));
    m_eventTable->setItem(0, 2, new QTableWidgetItem(label(oldState)));
    m_eventTable->setItem(0, 3, new QTableWidgetItem(label(newState)));
    m_eventTable->setItem(0, 4, new QTableWidgetItem(source));
    while (m_eventTable->rowCount() > 200)
        m_eventTable->removeRow(m_eventTable->rowCount() - 1);
}

void MainWindow::addEvent(const SpotInfo &s, const QString &oldState, const QString &newState,
                          const QString &source)
{
    const qint64 now = Parking::nowMs();
    m_db->addEvent(now, s.id, oldState, newState, source);
    addEventRow(now, s.id, oldState, newState, source);
}

void MainWindow::raiseAlarm(const QString &spotId, const QString &kind, const QString &message)
{
    const qint64 now = Parking::nowMs();
    const qint64 dbId = m_db->addAlarm(now, spotId, kind, message);
    const QString kindText = (kind == QStringLiteral("offline")) ? QStringLiteral("传感器离线")
                                                                 : QStringLiteral("超时占用");
    m_alarmTable->insertRow(0);
    m_alarmTable->setItem(0, 0, new QTableWidgetItem(QDateTime::fromMSecsSinceEpoch(now).toString(QStringLiteral("HH:mm:ss"))));
    m_alarmTable->setItem(0, 1, new QTableWidgetItem(spotId));
    m_alarmTable->setItem(0, 2, new QTableWidgetItem(kindText));
    m_alarmTable->setItem(0, 3, new QTableWidgetItem(message));
    m_alarmTable->setItem(0, 4, new QTableWidgetItem(QStringLiteral("未确认")));
    if (m_alarmTable->item(0, 2))
        m_alarmTable->item(0, 2)->setForeground(QColor("#c0392b"));
    m_alarmIds.insert(0, dbId);
    m_alarmAcked.insert(0, false);
    log(QStringLiteral("【告警】") + message);
}
