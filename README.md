# 校园停车位状态监测与引导系统（CampusParking）

《Qt应用程序开发》2026 秋季课程设计 —— 题目 30。

- `ParkingSimulator`：独立运行的**车位传感器模拟器**（控制台程序，TCP 客户端）
- `ParkingMonitor`：**监测端**（Qt Widgets 桌面程序，TCP 服务器 + 平面图 + SQLite + Qt Charts）
- `ParkingCore`：两端共用的协议常量

## 环境

- Qt 6.11.2（MinGW 64-bit）、Qt Creator 20.0.1、MinGW g++ 13.1.0
- Qt 模块：core gui widgets network sql charts
- C++17，Windows 11
- 无第三方库；无硬件（软件模拟）

## 构建

用 Qt Creator 打开 `CampusParking.pro`（subdirs），选 `Desktop Qt 6.11.2 MinGW 64-bit` 套件，构建即可。
命令行：

```
qmake CampusParking.pro
mingw32-make -j4
```

## 运行（先监测端，后模拟器）

1. 运行 `ParkingMonitor.exe`：自动监听 TCP **2026** 端口，界面出现。
2. 运行 `ParkingSimulator.exe`：控制台程序，自动连接 `127.0.0.1:2026` 并开始上报 24 个车位的状态。
3. 在模拟器控制台输入命令（回车执行）：

| 命令 | 作用 |
|---|---|
| `help` | 帮助 |
| `status` | 打印全部车位状态 |
| `occupy A-03` | 把 A-03 设为占用 |
| `leave A-03` | 设为空闲 |
| `reserve A-03 5` | 预约 A-03 5 分钟 |
| `hold A-03` | 锁定 A-03（不参与随机进出，便于做超时占用测试） |
| `unhold A-03` | 解除锁定 |
| `offline A-03` | 让节点静默（15 秒后监测端判离线、发告警） |
| `online A-03` | 恢复上报 |
| `quit` | 退出模拟器 |

模拟器还会自动随机模拟车辆进出（每车位每秒约 1.5% 概率）并每 5 秒发一次心跳。

## 协议

TCP 上的帧格式沿用实验 4 的做法：`QDataStream::Qt_5_12` 的 `QByteArray` 帧（4 字节长度 + UTF-8 JSON）。
接收端用 `startTransaction()/commitTransaction()` 循环读整帧，能处理粘包/半包。

| 方向 | msg_type | 字段 |
|---|---|---|
| 模拟器 → 监测端 | `telemetry` | `device_id`（如 A-01）、`seq`、`timestamp`、`payload.state`=free/occupied/reserved（reserved 时带 `payload.until`） |
| 模拟器 → 监测端 | `heartbeat` | `device_id`、`seq`、`timestamp` |
| 监测端 → 模拟器 | `command` | `device_id`、`command`=reserve/release、`params`（如 minutes）、`seq`、`timestamp` |
| 模拟器 → 监测端 | `ack` | `device_id`、`seq`（=命令序号）、`ok`、`error`、`timestamp` |

规则：

- 每个节点的 `seq` 递增；监测端遇到 `seq <= lastSeq` 的重复/过期帧会忽略并记日志。
- 未知 `device_id`、非法 `state`、非 JSON 对象都会被忽略并记日志，不影响其他节点。
- 心跳间隔 5 秒；超过 15 秒没收到任何消息 → 该节点离线（灰色），并发"传感器离线"告警；恢复上报后自动回到在线。
- 某车位连续占用超过 60 秒（演示阈值）→ "超时占用"告警。
- 预约到期由模拟器自动释放为空闲。
- 引导：入口在 C 区一侧，按 C→B→A、区内编号小的优先，推荐最近可用空位并用虚线框标出。

## 目录

```
CampusParking/
├─ CampusParking.pro          subdirs
├─ ParkingCore/
│   ├─ parkingprotocol.h      端口 2026、24 个车位、状态枚举、超时常量
│   └─ parkingcore.pri
├─ ParkingSimulator/          main.cpp simulator.h/.cpp ParkingSimulator.pro
└─ ParkingMonitor/            main.cpp mainwindow.h/.cpp
                              parkingserver.h/.cpp  serverworker.h/.cpp
                              database.h/.cpp       spotinfo.h
                              spotmapwidget.h/.cpp  spottablemodel.h/.cpp
                              ParkingMonitor.pro
```

## 数据库（parking.db，与 ParkingMonitor.exe 同目录）

| 表 | 说明 |
|---|---|
| `spot` | 车位当前状态：id, area, state, online, updated_at, occupied_since, reserved_until, last_seq |
| `event` | 状态变更事件：ts, spot_id, old_state, new_state, source |
| `alarm` | 告警：ts, spot_id, kind(offline/overstay), message, acked |
| `command_log` | 命令：ts, spot_id, command, seq, status, error |
| `stat` | 每 3 秒采样：ts, occupied, free_count, offline（占用率曲线用） |

## 界面（5 个页签）

1. **总览**：统计条（总/占用/空闲/预约/离线/最后更新）、自绘车位平面图（A/B/C 三区×8）、引导信息、车位详情、预约按钮（可选时长）。
2. **车位列表**：`QTableView` + `SpotTableModel`（`QAbstractTableModel`）+ `QSortFilterProxyModel` 过滤区域/状态。
3. **告警**：离线 / 超时占用列表，可选中并确认。
4. **历史与统计**：Qt Charts 占用率趋势曲线 + 最近 200 条状态事件表。
5. **通信日志**：收到的原始 JSON 与处理记录。

## 线程模型

| 线程 | 做什么 |
|---|---|
| 主线程 | 全部界面；SQLite 写入；每秒检查离线/超时；每 3 秒采样 |
| 每连接一个 worker 线程 | `ServerWorker` 被 `moveToThread`，负责 socket 读、QDataStream 拆帧、JSON 解析，信号用 `Qt::QueuedConnection` 回主线程 |
| 模拟器进程 | 24 个虚拟节点的状态机、心跳、命令应答（独立进程） |

共享的客户端列表由 `QMutex` 保护；广播时锁内只拷贝快照，锁外用 `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` 投递。

## 文档与截图（docs/）

- docs/2024414290212-胡炜烽-...-课程设计报告.docx —— 课程设计报告（13 页，五章）
- docs/开发计划甘特图.xlsx —— 开发计划甘特图
- docs/测试记录.md —— T01–T07 测试记录
- docs/AI使用记录.md —— AI 工具使用与问题分析
- docs/Release使用说明.md —— 可执行程序使用说明
- docs/screenshots/ —— 系统架构图与 5 张界面截图

## 自测用的环境变量（不影响正常使用）

- PARKING_SHOT=<目录>：启动后把 5 个页签各存一张 PNG 然后退出；
- PARKING_SHOT_DELAY=<ms>：截图前等待时长（默认 5000）；
- PARKING_AUTOTEST=<车位号>：4 秒后自动选中该车位并点击“预约该车位”。
## 交付物

- 报告、源码 zip、Release 可执行程序在 `C:\Users\22531\AI\QT\交付\`；
- 证据索引见 `docs/交付物与证据索引.md`；
- 答辩准备见 `docs/答辩准备.md`；
- 报告生成脚本在 `tools/`（make_course_report.py、make_gantt.py、make_arch.py、package.py）。
