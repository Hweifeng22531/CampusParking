# AI Coding 工具使用记录

工具：DeepSeek Harness 桌面版（deepseek-flash 模型）。

## 1. 关键 Prompt（≥3 条）

| 序号 | Prompt / 任务描述 | AI 输出摘要 | 本人修改、验证与理解 |
|---|---|---|---|
| 1 | 设计校园停车位监测的 JSON 协议：含 device_id、seq、timestamp、payload，支持 telemetry/heartbeat/command/ack 与离线、去重 | 给出四类消息字段、状态取值与 15 s 离线 / 60 s 超时阈值 | 采纳并写入 `ParkingCore/parkingprotocol.h`；用模拟器与假设备验证去重、离线告警 |
| 2 | QTcpServer 多客户端 + 子线程解析的 Qt 写法，说明对象属于哪个线程 | ServerWorker + moveToThread + `Qt::QueuedConnection`；锁内拷贝快照、锁外投递 | 改成每连接一个 QThread；自己补了断开去重（removeOne）和线程退出清理 |
| 3 | QWidget 自绘 3 区×8 车位平面图，状态配色、点击命中怎么写 | paintEvent + QPainter + `QHash<QString,QRectF>` 命中测试，发 spotClicked | 调整配色（绿/红/橙/灰）、加选中蓝框与推荐虚线框/★ |
| 4 | Qt Charts 画实时占用率曲线，X 轴时间、Y 轴 0–100% | QChartView + QLineSeries + QDateTimeAxis + QValueAxis | 限制 400 点、固定 Y 范围，加每 3 s 采样定时器 |
| 5 | Qt 6.11 下 QSortFilterProxyModel 过滤怎么写 | 给出 invalidateFilter 的写法 | 编译出现弃用警告 → 查头文件改为 begin/endFilterChange，构建 0 警告 |

## 2. 问题分析（≥2 个）

### 问题 1：`invalidateFilter()` 被 Qt 6.11 弃用

- 文件：`ParkingMonitor/spottablemodel.cpp`，`SpotFilterProxy::setAreaFilter / setStateFilter`。
- AI 写法调用 `invalidateFilter()`；Qt Creator 问题面板提示：
  `'void QSortFilterProxyModel::invalidateFilter()' is deprecated: Use begin/endFilterChange() instead [-Wdeprecated-declarations]`。
- 定位：查 `qsortfilterproxymodel.h`，确认 `beginFilterChange()` / `endFilterChange(Directions = Direction::Both)` 存在。
- 修改：`if (m_area == area) return; beginFilterChange(); m_area = area; endFilterChange();`（`#if QT_VERSION` 兼容分支保留旧版写法）。
- 重新编译 0 警告，过滤功能正常；提交 `3531b30`。

### 问题 2：退出时 ASSERT failure “Called object is not of the correct type”

- 现象：自检截图退出时出现 `ASSERT failure in MainWindow: "Called object is not of the correct type (class destructor may have already run)"`。
- 原因：`~MainWindow` 调用 `m_server->stopServer()` → `emit clientCountChanged(0)` → 仍连接着已进入析构的 `MainWindow::onClientCountChanged`。
- 修改：析构里先 `m_server->disconnect(this)` 再 `stopServer()`。
- 同时：`Database::close()` 里 `removeDatabase` 时仍持有 `m_db` 引用 → 报 `connection 'parking_db' is still in use`，改为先 `m_db = QSqlDatabase()` 再 remove。
- 修改后：退出 exit code 0、无断言、无警告。

### 问题 3：模拟器 stdin 线程调用私有成员

- AI 最初用 `QMetaObject::invokeMethod` 按名字调用 `ParkingSimulator::handleLine`，但它是 private 非 slot，moc 找不到，编译报 `not declared`。
- 修改：把 `handleLine` 声明为 public slot，并用 lambda 捕获调用；后台 `std::thread` 读 `std::cin` 后通过队列连接投递到主线程，避免阻塞 Qt 事件循环。
