# Release 可执行程序使用说明

目录内容：`ParkingMonitor.exe`、`ParkingSimulator.exe` + Qt 运行库（已自包含，无需安装 Qt）。

## 运行步骤

1. 双击 `ParkingMonitor.exe` → 自动监听 TCP 2026 端口，出现 5 个页签的主窗口。
2. 双击 `ParkingSimulator.exe` → 控制台程序，自动连接 `127.0.0.1:2026` 并上报 24 个车位；终端里可输入命令。
3. 监测端总览页即可看到彩色车位图与引导信息。

## 模拟器控制台命令

| 命令 | 作用 |
|---|---|
| `help` | 帮助 |
| `status` | 打印全部车位状态 |
| `occupy A-03` / `leave A-03` | 设为占用 / 空闲 |
| `reserve A-03 5` | 预约 5 分钟 |
| `offline A-03` / `online A-03` | 让节点静默（15 s 后判离线）/ 恢复 |
| `hold A-03` / `unhold A-03` | 锁定状态不随机变化 / 解除 |
| `quit` | 退出 |

> 若控制台中文显示为乱码，把窗口字体设为 Consolas 或使用 Windows Terminal 打开即可。

## 数据文件

`parking.db`（SQLite）生成在程序所在目录，保存车位状态、事件、告警、命令记录与统计采样。删除即可重置。

## 环境

Windows 10/11 64 位。Qt 6.11.2 MinGW 64-bit 运行库（Qt6Core/Gui/Widgets/Network/Sql/Charts/OpenGL/OpenGLWidgets、platforms、sqldrivers、styles、MinGW 运行时 DLL）已随包附带。
