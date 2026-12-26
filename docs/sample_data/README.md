# 样例测试数据（docs/sample_data）

来自 2026-12-26 17:55—17:56 的一次 72 秒联调运行的 `parking.db`（offscreen 截图场景）：

运行脚本：启动 ParkingMonitor（offscreen）→ 启动 ParkingSimulator → 依次执行
`leave A-03` → `occupy A-03` → `reserve B-02 5` → `hold B-04` → `leave B-04` → `occupy B-04` → `offline A-05` → `hold C-06` → `leave C-06` → 等待 72 秒 → 自动截图退出。

| 文件 | 内容 | 行数 |
|---|---|---|
| `spot.csv` | 24 个车位在退出时刻的状态（spot 表） | 24 |
| `event.csv` | 状态变更事件（event 表） | 31 |
| `alarm.csv` | 告警（alarm 表）：1 条 offline + 6 条 overstay | 7 |
| `stat.csv` | 每 3 s 的占用率采样（stat 表） | 24 |

另有 `alarm` 中 kind=offline 为“传感器 A-05 离线（超过 15 秒未上报）”，
kind=overstay 为若干车位“连续占用超过 60 秒，疑似超时占用”。

样例报文见 `docs/协议说明.md`；测试结论见 `docs/测试记录.md`。
原始 `parking.db` 运行在提交的 Release 程序同目录下自动生成。
