# -*- coding: utf-8 -*-
"""生成系统架构与数据流图（报告 2.1）"""
from PIL import Image, ImageDraw, ImageFont

W, H = 1360, 780
img = Image.new("RGB", (W, H), "white")
d = ImageDraw.Draw(img)

FONT = r"C:\Windows\Fonts\msyh.ttc"
FONTB = r"C:\Windows\Fonts\msyhbd.ttc"


def f(size, bold=False):
    try:
        return ImageFont.truetype(FONTB if bold else FONT, size)
    except Exception:
        return ImageFont.truetype(FONT, size)


def box(rect, fill, outline, title=None, lines=(), ts=20, ls=15, tcolor="#15324a"):
    x0, y0, x1, y1 = rect
    d.rounded_rectangle(rect, radius=10, fill=fill, outline=outline, width=2)
    y = y0 + 10
    if title:
        tw = d.textlength(title, font=f(ts, True))
        d.text(((x0 + x1 - tw) / 2, y), title, font=f(ts, True), fill=tcolor)
        y += ts + 10
    for ln in lines:
        tw = d.textlength(ln, font=f(ls))
        d.text(((x0 + x1 - tw) / 2, y), ln, font=f(ls), fill="#333333")
        y += ls + 6


def arrow(x0, y0, x1, y1, color="#2f6db3", width=3, both=False):
    d.line([(x0, y0), (x1, y1)], fill=color, width=width)
    import math
    ang = math.atan2(y1 - y0, x1 - x0)

    def head(x, y, a):
        L, S = 12, 6
        p1 = (x - L * math.cos(a) + S * math.sin(a), y - L * math.sin(a) - S * math.cos(a))
        p2 = (x - L * math.cos(a) - S * math.sin(a), y - L * math.sin(a) + S * math.cos(a))
        d.polygon([(x, y), p1, p2], fill=color)

    head(x1, y1, ang)
    if both:
        head(x0, y0, ang + math.pi)


# 标题
t = "校园停车位状态监测与引导系统 · 系统架构与数据流"
d.text(((W - d.textlength(t, font=f(26, True))) / 2, 14), t, font=f(26, True), fill="#15324a")

# 模拟器进程
box((24, 120, 292, 650), "#fff3e0", "#e67e22",
    "ParkingSimulator", ["（独立进程，控制台程序）", "", "24 个虚拟车位节点", "SimSpot 状态机",
                          "每 5 s 心跳", "状态变化即发 telemetry", "", "接收 command → 回 ack",
                          "随机车辆进出", "hold / offline 演示命令"], ts=20, ls=15)

# 监测端大框
d.rounded_rectangle((330, 70, 1015, 760), radius=12, outline="#1f4e79", width=3, fill="#f7fbff")
d.text((350, 78), "ParkingMonitor（Qt Widgets 桌面程序）", font=f(21, True), fill="#15324a")

box((356, 125, 990, 292), "#e8f1fb", "#2f6db3", "通信接入层",
    ["ParkingServer : QTcpServer（监听 2026）", "incomingConnection → 每个连接 new ServerWorker → moveToThread(QThread)",
     "ServerWorker::onReadyRead：QDataStream::Qt_5_12 事务拆帧 → QJsonObject",
     "QMutex 保护连接表；跨线程信号用 Qt::QueuedConnection"], ts=19, ls=15)

box((356, 322, 990, 488), "#eaf7ee", "#27ae60", "业务层（主线程 MainWindow）",
    ["applyTelemetry / applyHeartbeat / applyAck：状态机 + seq 去重 + 校验",
     "onTick(1 s)：15 s 无消息 → 离线告警；occupied > 60 s → 超时占用告警",
     "refreshGuide：按 C→B→A 找最近空位；refreshAll → map / model / 统计",
     "onSample(3 s)：占用率采样 → Qt Charts + stat 表"], ts=19, ls=15)

box((356, 515, 652, 745), "#f3eefc", "#8e44ad", "持久化层 Database",
    ["SQLite  parking.db", "spot / event / alarm", "command_log / stat", "QSqlDatabase + QSqlQuery"], ts=19, ls=15)

box((676, 515, 990, 745), "#e9f6f8", "#16a085", "界面层（5 个 QTab 页）",
    ["总览：自绘 ParkingMapWidget", "车位列表：QTableView +", "  SpotTableModel + SpotFilterProxy",
     "告警 / 历史与统计（Qt Charts）", "通信日志 QPlainTextEdit"], ts=19, ls=15)

box((1060, 515, 1340, 745), "#fdf2e9", "#e67e22", "parking.db",
    ["SQLite 文件", "", "保存上次状态、", "状态事件、告警、", "命令与统计采样"], ts=19, ls=15)

# 箭头：模拟器 <-> 接入层
arrow(292, 300, 352, 185)


arrow(352, 255, 292, 400)


# 层间箭头
arrow(673, 292, 673, 320)
d.text((684, 294), "jsonReceived(QJsonObject)  QueuedConnection", font=f(13), fill="#2f6db3")
arrow(500, 488, 500, 513)
d.text((508, 490), "saveSpot / addEvent / addAlarm / addStat", font=f(13), fill="#2f6db3")
arrow(760, 488, 760, 513, both=True)
d.text((770, 470), "setSpots / refreshAll", font=f(12), fill="#2f6db3")
arrow(652, 630, 676, 630, both=True)
arrow(990, 630, 1060, 630, both=True)
d.text((1000, 606), "读写", font=f(13), fill="#2f6db3")

out = r"C:\Users\22531\AI\QT\CampusParking\docs\screenshots\00_系统架构与数据流.png"
img.save(out)
print("saved", out)
