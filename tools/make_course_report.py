# -*- coding: utf-8 -*-
"""生成课程设计报告（按 03_课程设计报告模板 的五章结构）"""
import os

from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

ROOT = r"C:\Users\22531\AI\QT\CampusParking"
SHOTS = os.path.join(ROOT, "docs", "screenshots")
OUT = os.path.join(ROOT, "docs", "2024414290212-胡炜烽-校园停车位状态监测与引导系统-课程设计报告.docx")

doc = Document()

sec = doc.sections[0]
sec.top_margin = Cm(2.2)
sec.bottom_margin = Cm(2.0)
sec.left_margin = Cm(2.3)
sec.right_margin = Cm(2.3)

# ---------- 基础样式 ----------
st = doc.styles["Normal"]
st.font.name = "Times New Roman"
st.font.size = Pt(10.5)
st.element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
st.paragraph_format.line_spacing = 1.25
st.paragraph_format.space_after = Pt(3)

for name, size in (("Heading 1", 15), ("Heading 2", 12), ("Heading 3", 11)):
    hs = doc.styles[name]
    hs.font.size = Pt(size)
    hs.font.bold = True
    hs.font.color.rgb = RGBColor(0, 0, 0)
    hs.font.name = "Times New Roman"
    hs.element.rPr.rFonts.set(qn("w:eastAsia"), "黑体")
    hs.paragraph_format.space_before = Pt(10 if name == "Heading 1" else 6)
    hs.paragraph_format.space_after = Pt(4)

# 页脚
footer = sec.footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
fr = footer.add_run("《Qt应用程序开发》课程设计报告 · 胡炜烽 2024414290212 · 校园停车位状态监测与引导系统")
fr.font.size = Pt(8)
fr.font.color.rgb = RGBColor(0x80, 0x80, 0x80)


def shade(cell, color):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), color)
    tcPr.append(shd)


def H1(text):
    return doc.add_heading(text, level=1)


def H2(text):
    return doc.add_heading(text, level=2)


def P(text="", size=10.5, bold=False, align=None, space_after=3, color=None):
    p = doc.add_paragraph()
    p.paragraph_format.space_after = Pt(space_after)
    if align == "center":
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run(text)
    r.font.size = Pt(size)
    r.font.bold = bold
    if color:
        r.font.color.rgb = RGBColor(*color)
    return p


def BULLET(text):
    p = doc.add_paragraph(style="List Bullet")
    p.paragraph_format.space_after = Pt(2)
    r = p.add_run(text)
    r.font.size = Pt(10.5)
    return p


def CODE(text):
    for ln in text.strip("\n").split("\n"):
        p = doc.add_paragraph()
        pf = p.paragraph_format
        pf.space_after = Pt(0)
        pf.line_spacing = 1.0
        pf.left_indent = Cm(0.35)
        r = p.add_run(ln if ln else " ")
        r.font.name = "Consolas"
        r.font.size = Pt(8)
        r._element.rPr.rFonts.set(qn("w:eastAsia"), "Consolas")


def CAPTION(text):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(8)
    r = p.add_run(text)
    r.font.size = Pt(8.5)
    r.font.color.rgb = RGBColor(0x59, 0x59, 0x59)


def FIG(fname, caption, width=14.6):
    doc.add_picture(os.path.join(SHOTS, fname), width=Cm(width))
    doc.paragraphs[-1].alignment = WD_ALIGN_PARAGRAPH.CENTER
    doc.paragraphs[-1].paragraph_format.space_after = Pt(1)
    CAPTION(caption)


def fix_widths(t, widths):
    t.autofit = False
    tbl = t._tbl
    layout = OxmlElement("w:tblLayout")
    layout.set(qn("w:type"), "fixed")
    tbl.tblPr.append(layout)
    for i, gc in enumerate(tbl.tblGrid.gridCol_lst):
        if i < len(widths):
            gc.set(qn("w:w"), str(int(Cm(widths[i]).twips)))
    for row in t.rows:
        for i, w in enumerate(widths):
            row.cells[i].width = Cm(w)


def TABLE(headers, rows, widths, fs=8.5, header_fill="D9E2F3"):
    t = doc.add_table(rows=1, cols=len(headers))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    for i, h in enumerate(headers):
        c = t.rows[0].cells[i]
        c.text = ""
        p = c.paragraphs[0]
        p.paragraph_format.space_after = Pt(0)
        r = p.add_run(h)
        r.font.size = Pt(fs)
        r.font.bold = True
        shade(c, header_fill)
    for row in rows:
        cells = t.add_row().cells
        for i, v in enumerate(row):
            cells[i].text = ""
            p = cells[i].paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            p.paragraph_format.line_spacing = 1.05
            r = p.add_run(str(v))
            r.font.size = Pt(fs)
    fix_widths(t, widths)
    # 表后留白
    sp = doc.add_paragraph()
    sp.paragraph_format.space_after = Pt(2)
    return t


# =====================================================================
# 封面
# =====================================================================
for _ in range(3):
    doc.add_paragraph()
p = doc.add_paragraph(); p.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = p.add_run("东莞理工学院"); r.font.size = Pt(26); r.font.bold = True
p = doc.add_paragraph(); p.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = p.add_run("计算机科学与技术学院"); r.font.size = Pt(22); r.font.bold = True
p = doc.add_paragraph(); p.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = p.add_run("2026 秋季学期"); r.font.size = Pt(15)
doc.add_paragraph()
p = doc.add_paragraph(); p.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = p.add_run("《Qt 应用程序开发》课程设计报告"); r.font.size = Pt(24); r.font.bold = True
doc.add_paragraph()
doc.add_paragraph()

info_rows = [
    ("项目名称", "校园停车位状态监测与引导系统（CampusParking）"),
    ("选题方向", "智慧校园与信息终端（题库第 30 题）"),
    ("专业班级", "软件 2 班"),
    ("学号", "2024414290212"),
    ("姓名", "胡炜烽"),
    ("指导教师", "刘文果"),
    ("硬件与数据条件", "软件模拟：独立进程 ParkingSimulator 模拟 24 个车位传感器节点（TCP + JSON），无真实硬件"),
    ("完成日期", "2026-12-27"),
]
t = doc.add_table(rows=len(info_rows), cols=2)
t.style = "Table Grid"
t.alignment = WD_TABLE_ALIGNMENT.CENTER
for i, (k, v) in enumerate(info_rows):
    t.rows[i].cells[0].text = ""
    t.rows[i].cells[0].paragraphs[0].add_run(k).font.size = Pt(11)
    shade(t.rows[i].cells[0], "E8EEF7")
    t.rows[i].cells[1].text = ""
    t.rows[i].cells[1].paragraphs[0].add_run(v).font.size = Pt(11)
    t.rows[i].cells[0].width = Cm(3.2)
    t.rows[i].cells[1].width = Cm(12.3)
fix_widths(t, [3.2, 12.3])

doc.add_page_break()

# =====================================================================
H1("一、设计任务说明")

H2("1.1 项目背景、目标与选题说明")
P("校园停车位紧张，车辆进校后常常不知道哪个区域还有空位。本项目实现一个 Qt 桌面端“校园停车位状态监测与引导系统”："
  "实时展示 A、B、C 三个区共 24 个车位的占用状态、空余数量和状态更新时间；给出最近可用车位的引导信息；"
  "把状态变化、告警、命令与统计采样持久化到 SQLite，供历史查询。选题来自题库第 30 题。")
P("系统采用软件模拟路线：独立进程 ParkingSimulator 模拟 24 个车位传感器节点，通过 TCP 发送结构化 JSON 报文；"
  "Qt 端 ParkingMonitor 负责接入、解析、状态展示、命令下发与数据存储。Qt 端承担设备管理、数据处理与界面交互职责；"
  "项目不使用真实 ESP32，也不涉及摄像头。")
P("目标用户：校园停车管理人员（关注总览、告警与历史统计）和进校驾驶人（关注空余数量与最近可用车位的引导）。")
P("主要风险与应对：① 采用软件模拟，没有真实车位传感器，只能验证通信与业务链路——模拟器与真实设备共用同一条解析链路；② 模拟器随机车辆进出会使演示状态不可控——增加 hold/unhold 命令锁定车位来稳定复现；③ 数据规模只有 24 个车位，不做性能结论；④ Qt 6.11 与示例的版本差异——QDataStream 固定 Qt_5_12 保持协议兼容。")

H2("1.2 核心功能与需求分析")
P("Qt 界面页面规划：总览（统计条＋自绘车位平面图＋引导/详情/预约）、车位列表（QTableView＋Model/View 筛选）、告警、历史与统计（Qt Charts＋事件表）、通信日志，共 5 个页签（详见 2.7）。")
TABLE(["编号", "功能", "输入 / 处理 / 输出", "必做/拓展"], [
    ["F01", "车位状态接入", "输入 telemetry JSON（device_id、seq、timestamp、payload.state）；校验 device_id / state、seq 去重；输出 24 个车位状态", "必做"],
    ["F02", "车位平面图", "A/B/C 三区×8 车位自绘平面图，绿空闲 / 红占用 / 橙预约 / 灰离线，点击选中", "必做"],
    ["F03", "统计与更新时间", "总车位、占用、空闲、预约、离线数量；最后更新时间；分区统计", "必做"],
    ["F04", "引导信息", "入口在 C 区一侧，按 C→B→A 找最近可用空位，虚线框 + 推荐文字", "必做"],
    ["F05", "数据持久化", "SQLite 记录 spot / event / alarm / command_log / stat", "必做"],
    ["F06", "通信日志", "显示收到的原始 JSON 与处理记录", "必做"],
    ["F07", "预约命令与应答", "界面发 command reserve → 模拟器回 ack → 车位变预约；command_log 记录", "拓展"],
    ["F08", "心跳与离线告警", "模拟器每 5 s 心跳；超过 15 s 无消息判离线并发告警", "拓展"],
    ["F09", "超时占用告警", "车位连续占用超过 60 s 发告警，可在告警页确认", "拓展"],
    ["F10", "占用率趋势曲线", "每 3 s 采样，Qt Charts 画占用率曲线，保留最近 400 个点", "拓展"],
    ["F11", "车位列表筛选", "QTableView + QAbstractTableModel + QSortFilterProxyModel，按区域/状态过滤", "拓展"],
], [1.0, 2.3, 9.4, 1.7])
CAPTION("表 1-1 功能需求清单（必做 6 项，拓展 5 项）")

H2("1.3 硬件条件、数据来源与开发环境")
TABLE(["项目项", "具体配置 / 说明"], [
    ["硬件 / 设备", "软件模拟（无硬件）：独立进程 ParkingSimulator 模拟 24 个车位传感器节点（A-01…C-08）"],
    ["数据来源", "模拟器生成的 JSON 报文（状态随机转移 + 手动命令），不是界面里直接生成的随机数"],
    ["Qt 版本与编译器", "Qt 6.11.2（MinGW 64-bit）/ MinGW g++ 13.1.0 / Qt Creator 20.0.1"],
    ["C++ 标准与操作系统", "C++17 / Windows 11 64 位"],
    ["第三方库 / 工具", "无第三方库；Qt 模块：widgets、network、sql、charts；Git 2.56"],
], [3.2, 11.6])
CAPTION("表 1-2 开发环境")

H2("1.4 开发计划")
P("项目 2026-12-23 启动，截止 12-31，按 9 天排期（图 1-1，完整文件见 docs/开发计划甘特图.xlsx）。"
  "实际进度：12-23 当天完成了工程骨架、模拟器、监测端 v1 与无界面联调，比计划提前；"
  "12-25—26 完成界面截图、预约应答与告警复现测试（T01–T07）；文档与报告在 12-27 前完成。")
FIG("06_开发计划甘特图.png", "图 1-1 开发计划甘特图（2026-12-23 — 12-31，17 项任务）", width=16.2)

# =====================================================================
H1("二、系统架构设计")

H2("2.1 系统总体架构与数据流")
FIG("00_系统架构与数据流.png", "图 2-1 系统总体架构与数据流", width=16.2)
P("上行数据流：模拟器 24 个虚拟节点通过 TCP 127.0.0.1:2026 发送 telemetry / heartbeat / ack → "
  "ParkingServer 接受连接 → 每个连接创建一个 ServerWorker 并 moveToThread 到独立 QThread → "
  "onReadyRead 用 QDataStream 事务机制拆帧、解析为 QJsonObject → 以 Qt::QueuedConnection 信号发回主线程 → "
  "applyTelemetry / applyHeartbeat / applyAck 更新 SpotInfo[24]，并刷新界面、写 SQLite。")
P("下行数据流：在界面选中车位并点击“预约该车位”→ onReserveClicked 组装 command JSON → "
  "ParkingServer::sendToAll 把写操作投递到各 worker 线程 → 模拟器收到 command 后改状态并回 ack → "
  "主线程 applyAck 更新 command_log 状态并提示。")

H2("2.2 模块划分与职责")
TABLE(["模块", "主要职责", "输入与输出", "关键类 / 函数及技术"], [
    ["设备模拟层\nParkingSimulator", "24 个虚拟节点的状态机、5 s 心跳、命令应答、随机车辆进出", "输入 command；输出 telemetry/heartbeat/ack", "SimSpot、ParkingSimulator::tick / handleCommand；QTcpSocket"],
    ["通信接入层\nParkingServer + ServerWorker", "监听 2026 端口；每连接一个 QThread；拆帧、解析、回发", "字节流 ↔ QJsonObject", "QTcpServer::incomingConnection、QThread、moveToThread、QueuedConnection"],
    ["协议解析与业务层\nMainWindow", "校验、seq 去重、状态维护、离线/超时告警、引导计算", "QJsonObject → SpotInfo[24] / 告警 / 事件", "applyTelemetry / applyHeartbeat / applyAck / onTick / refreshGuide"],
    ["持久化层\nDatabase", "SQLite 5 张表的读写", "SpotInfo / event / alarm / command / stat ↔ parking.db", "QSqlDatabase、QSqlQuery（QSQLITE 驱动）"],
    ["界面层", "5 个 QTab 页；平面图、列表、告警、图表、日志", "状态 → 界面元素", "ParkingMapWidget(paintEvent)、SpotTableModel、SpotFilterProxy、QChartView、QPlainTextEdit"],
], [2.5, 3.4, 3.6, 5.3])
CAPTION("表 2-1 模块划分与职责")

H2("2.3 数据模型与持久化设计")
TABLE(["数据表 / 文件", "字段 / 数据项", "类型 / 格式", "含义与用途"], [
    ["spot", "id, area, state, online, updated_at, occupied_since, reserved_until, last_seq", "TEXT / INTEGER", "24 个车位的当前状态，启动时读回上次状态（先按离线显示）"],
    ["event", "id, ts, spot_id, old_state, new_state, source", "INTEGER / TEXT", "每次状态变化一条（telemetry 或 timeout）"],
    ["alarm", "id, ts, spot_id, kind, message, acked", "INTEGER / TEXT", "offline / overstay 告警，acked 记录是否已确认"],
    ["command_log", "id, ts, spot_id, command, seq, status, error", "INTEGER / TEXT", "命令下发与 ack 结果（已发送/成功/失败）"],
    ["stat", "id, ts, occupied, free_count, offline", "INTEGER", "每 3 s 一条采样，重启后用于恢复曲线"],
    ["parking.db", "SQLite 数据库文件", "同 ParkingMonitor.exe 目录", "持久化文件，运行数据都在里面"],
], [1.8, 5.4, 2.2, 5.4])
CAPTION("表 2-2 数据表与关键字段")

H2("2.4 设备通信与消息协议设计")
P("通信方式：TCP，端口 2026，127.0.0.1。传输帧沿用实验 4 的做法——QDataStream::Qt_5_12 的 QByteArray 帧"
  "（4 字节大端长度 + UTF-8 JSON 字节）；接收端用 startTransaction()/commitTransaction() 循环读整帧，"
  "能正确处理 TCP 粘包与半包。")
TABLE(["消息方向", "传输方式", "消息类型", "字段 / 数据格式", "异常处理"], [
    ["设备 → Qt", "TCP JSON 帧", "telemetry", "device_id（如 A-03）, seq, timestamp, payload.state=free/occupied/reserved；reserved 时带 payload.until", "未知 device_id、非法 state 忽略并记日志；seq≤lastSeq 的重复/过期帧忽略"],
    ["设备 → Qt", "TCP JSON 帧", "heartbeat", "device_id, seq, timestamp", "超过 15 s 没收到任何消息 → 判离线并发 alarm(offline)；恢复上报后自动在线"],
    ["Qt → 设备", "TCP JSON 帧", "command", "device_id, command=reserve/release, params.minutes, seq, timestamp", "模拟器回 ack(ok=false,error)；command_log 记失败并弹窗"],
    ["设备 → Qt", "TCP JSON 帧", "ack", "device_id, seq（同命令）, ok, error, timestamp", "更新 command_log.status（成功/失败）"],
], [1.5, 1.4, 1.5, 5.6, 4.8])
CAPTION("表 2-3 消息协议")
P("典型报文（摘自运行日志）：", size=9.5)
CODE('''← {"msg_type":"telemetry","device_id":"A-03","seq":12,"timestamp":1798278925000,"payload":{"state":"occupied"}}
← {"msg_type":"heartbeat","device_id":"A-03","seq":13,"timestamp":1798278965000}
→ {"msg_type":"command","device_id":"A-03","command":"reserve","seq":1,"timestamp":1798278998367,"params":{"minutes":5}}
← {"msg_type":"ack","device_id":"A-03","seq":1,"ok":true,"error":"","timestamp":1798278998394}''')
CAPTION("图 2-2 典型 telemetry / heartbeat / command / ack 报文")

H2("2.5 多线程与异步任务设计")
TABLE(["线程 / 任务", "执行内容", "启动 / 停止方式", "与 UI 或其他模块的通信"], [
    ["主线程", "界面显示与交互；SQLite 写入；QTimer 1 s onTick（离线/超时占用检查）、3 s onSample（采样）", "程序启动 / 退出", "信号与槽；直接调用 MainWindow 的槽"],
    ["每连接 worker 线程", "ServerWorker：socket 读、QDataStream 拆帧、JSON 解析", "incomingConnection 里 new QThread + moveToThread；断开时 quit + deleteLater", "Qt::QueuedConnection 的 jsonReceived / logMessage / closed 信号"],
    ["模拟器进程", "24 个虚拟节点的状态机、心跳、命令应答", "独立进程，随监测端用同一份协议", "TCP JSON 帧（与真实设备同一条解析链路）"],
], [2.0, 5.2, 4.0, 3.6])
CAPTION("表 2-4 线程 / 异步任务")
P("共享的客户端列表 m_clients / m_threads 由 QMutex 保护：锁内只拷贝列表快照，锁外再逐个用 "
  "QMetaObject::invokeMethod(..., Qt::QueuedConnection) 投递发送；绝不在 GUI 线程直接写别人的 socket。")

H2("2.6 摄像头 / 多媒体功能设计")
P("不适用：本题为车位状态监测与引导，不涉及摄像头、图片或视频处理。")

H2("2.7 Qt 界面设计与 Model/View 组织")
P("主窗口用 QTabWidget 组织 5 个页面：总览、车位列表、告警、历史与统计、通信日志。")
BULLET("总览：顶部统计条（总车位 / 占用 / 空闲 / 预约 / 离线、最后更新）；左侧自绘车位平面图；右侧“引导信息”“图例”“车位详情”和“预约该车位”按钮与时长 SpinBox。")
BULLET("平面图 ParkingMapWidget：继承 QWidget 重写 paintEvent，QPainter 画 3 区×8 的圆角车位块。颜色 #27ae60 空闲 / #e74c3c 占用 / #f39c12 预约 / #b2bec3 离线；选中 4px 蓝框，推荐位虚线框 + ★；mousePressEvent 用 QHash<QString,QRectF> 命中测试并发 spotClicked。")
BULLET("车位列表：QTableView → SpotFilterProxy（QSortFilterProxyModel）→ SpotTableModel（QAbstractTableModel）。7 列：车位、区域、状态、节点、最后更新、预约截止、最近序号；按区域、状态过滤，按状态设置前景色。")
BULLET("历史与统计：QChartView + QLineSeries + QDateTimeAxis + QValueAxis（0–100%），每 3 s 采样 append 并保留最近 400 点；下方是最近 200 条状态事件表。")
BULLET("通信日志：QPlainTextEdit，maximumBlockCount=3000，显示原始 JSON 与处理记录。")

# =====================================================================
H1("三、系统实现与测试")

H2("3.1 系统界面与核心功能实现")
FIG("01_总览_平面图与引导.png", "图 3-1 总览页：车位平面图、统计条、引导信息（推荐 C-04）")
P("图 3-1 证明 F02/F03/F04/F08：24 格按区排布，绿/红/橙/灰四色对应空闲/占用/预约/离线；"
  "顶部显示“总车位 24｜占用 14｜空闲 8｜预约 1｜离线 1”，右上角有最后更新时间；"
  "A-05 因离线显示灰色，B-02 显示预约橙色；引导栏给出“推荐车位：C-04（入口最近的可用空位）”，图上相应方块带虚线框和 ★。", size=9.5)
FIG("02_车位列表.png", "图 3-2 车位列表：QTableView + SpotTableModel + SpotFilterProxy")
P("图 3-2 证明 F11：24 行车位，7 列，行文字颜色随状态变化；顶部可按区域（全部/A/B/C）与状态（全部/空闲/占用/预约/离线）筛选，"
  "筛选由 QSortFilterProxyModel 完成。", size=9.5)
FIG("03_告警.png", "图 3-3 告警页：传感器离线与超时占用告警（可见 7 条）")
P("图 3-3 证明 F08/F09：列表含时间、车位、类型、说明、状态。此处可见 A-05 的“传感器离线”告警，"
  "以及 B-04、A-03 等 6 条“连续占用超过 60 秒，疑似超时占用”。选中一行可点“确认选中告警”，状态列变“已确认”并写 alarm.acked=1。", size=9.5)
FIG("04_历史与统计.png", "图 3-4 历史与统计：Qt Charts 占用率曲线 + 最近状态变更事件")
P("图 3-4 证明 F10：上面是每 3 s 采样的占用率曲线（Y 轴 0–100%，X 轴时间 HH:mm:ss），"
  "下面是来自 SQLite event 表的最近事件（时间、车位、原状态、新状态、来源）。", size=9.5)
FIG("05_通信日志.png", "图 3-5 通信日志：收到的原始 JSON 与处理记录")
P("图 3-5 证明 F01/F06/F08：日志逐行显示时间戳 + 收到的原始 JSON 帧；可看到 telemetry、heartbeat、ack 以及“用户/车位恢复在线”等处理记录。", size=9.5)

H2("3.2 功能测试与异常测试")
P("共 7 个测试用例，覆盖正常接入、状态变化、心跳离线、超时占用、预约命令应答、非法/重复数据与重启持久化。"
  "其中 T01–T05 在 72 秒的运行场景中一并复现，T06 用“假设备”TCP 客户端构造异常帧，T07 在同一目录重启程序。")
TABLE(["编号", "测试条件 / 输入", "操作步骤", "预期结果", "实际结果与证据"], [
    ["T01", "正常接入：先开监测端再开模拟器", "启动 ParkingMonitor 与 ParkingSimulator", "24 个车位由灰变彩色，统计正确", "通过：图 3-1 显示“总车位 24｜占用 14｜空闲 8｜预约 1｜离线 1”；spot 表 24 行"],
    ["T02", "状态变化：模拟器输入 leave A-03 → occupy A-03", "在模拟器控制台逐条执行命令", "A-03 变红，空闲数 −1，event、日志新增", "通过：event 表新增 free→occupied(s=telemetry)；图 3-4 事件表可见"],
    ["T03", "心跳/离线：offline A-05 → 等 15 s → online A-05", "模拟器命令让 A-05 静默，再恢复", "15 s 后 A-05 变灰并出现传感器离线告警；恢复后在线", "通过：图 3-3 第 7 行“传感器 A-05 离线（超过 15 秒未上报）”；图 3-1 中 A-05 为灰色"],
    ["T04", "超时占用：hold B-04 → occupy B-04 → 等 60 s", "锁定车位后保持占用，等待 60 s", "出现“超时占用”告警", "通过：图 3-3 第 1 行“车位 B-04 连续占用超过 60 秒，疑似超时占用”（alarm kind=overstay）"],
    ["T05", "预约命令：选中空闲 A-03，预约 5 分钟", "点击“预约该车位”（自测用 PARKING_AUTOTEST=A-03 自动触发）", "发 command → 模拟器 ack ok → A-03 变预约；command_log 成功", "通过：command_log( spot=A-03, reserve, seq=1, status=成功)；spot A-03 state=reserved，reserved_until=+5 分钟；event free→reserved"],
    ["T06", "非法/重复数据：未知 device_id=Z-99；state=flying；重复 seq=1；非法 JSON 帧", "用 TCP 客户端向 2026 端口发 4 种异常帧", "日志记“已忽略”，程序不崩，其他车位正常", "通过：日志出现“非法设备编号，已忽略：Z-99”“非法状态值：flying（A-01），已忽略”“重复或过期序号 seq=1（A-01），已忽略”“非法 JSON（不是对象），已忽略”；进程存活，A-01 仍为 free、seq=1"],
    ["T07", "重启持久化：关闭后在同一目录再次启动", "用同一 parking.db 重启监测端", "能正常加载上次状态与历史，无报错退出", "通过：再次启动 exit code 0，5 页截图正常；spot / event / alarm / stat 数据仍在"],
], [0.9, 3.0, 2.7, 3.1, 5.3], fs=7.8)
CAPTION("表 3-1 功能测试与异常测试")

H2("3.3 设备接入或模拟运行验证")
P("监测端实际收到的报文（节选，来自“通信日志”页）：")
CODE('''← {"device_id":"A-01","msg_type":"telemetry","payload":{"state":"occupied"},"seq":2,"timestamp":1798278827415}
← {"device_id":"A-02","msg_type":"heartbeat","seq":3,"timestamp":1798278832416}
→ 发送命令 reserve A-03，5 分钟，seq=1
← {"msg_type":"ack","device_id":"A-03","seq":1,"ok":true,"error":"","timestamp":1798278998394}
收到应答 ack：seq=1 成功''')
P("一次 72 秒的联调运行后 SQLite 的统计：spot 24 行、event 31 条、alarm 7 条（1 条 offline + 6 条 overstay）、stat 24 条"
  "（每 3 s 一次）。T06 的异常帧测试中，程序保持存活，合法遥测 A-01 的状态与 seq 未被异常帧改变。"
  "这些数据都可在 parking.db 中用 SQL 复核。")

H2("3.4 Git 版本管理记录")
P("仓库地址：https://github.com/Hweifeng22531/CampusParking （main 分支，随进度持续提交）")
P("提交历史（git log --oneline 摘要）：")
CODE('''3531b30 fix: 用 begin/endFilterChange 替代已弃用的 invalidateFilter，消除 Qt 6.11 警告
55acac2 docs: 添加开发计划甘特图（2026-12-23 至 12-31，17 项任务）
b172b78 docs: 添加 README（结构、协议、运行与线程模型）
f83ff01 feat: 监测端界面（平面图/总览/告警/图表/日志）与主逻辑
3e26581 feat: SQLite 持久化与 SpotTableModel/FilterProxy
9f86efa feat: 监测端 TCP 服务器与每连接线程模型
8e27022 feat: 独立车位模拟器 ParkingSimulator（24 节点状态机/心跳/命令应答）
80ebed4 chore: 初始化 CampusParking subdirs 工程与协议常量
（后续：测试记录、AI 记录、报告与 Release 打包等提交见仓库最新历史）''')
P("关键提交说明：80ebed4 搭骨架与协议常量；8e27022 独立模拟器；9f86efa 引入每连接 QThread 的服务器；"
  "3e26581 SQLite 持久化与 Model/View；f83ff01 界面与业务主逻辑；3531b30 修复 Qt 6.11 弃用 API 警告。"
  "另有 fix 提交修复退出断言、removeDatabase 警告等。")

# =====================================================================
H1("四、AI Coding 工具使用记录")

H2("4.1 AI 工具使用情况")
TABLE(["AI 工具名称", "版本 / 平台", "使用环节与用途", "本人审查 / 修改方式"], [
    ["DeepSeek", "DeepSeek Harness 桌面版（deepseek-flash 模型）", "需求与协议讨论、工程骨架与关键类代码生成、编译报错定位、测试设计、文档结构整理",
     "逐段阅读并编译运行；核对线程归属与信号连接；对 AI 方案做修改（如弃用 API 替换、析构顺序修复）；用无界面联调和界面截图验证"],
], [1.8, 3.0, 5.3, 4.9])
CAPTION("表 4-1 AI 工具使用情况")

H2("4.2 关键 Prompt 与使用过程记录")
TABLE(["序号", "Prompt 或任务描述", "AI 输出摘要", "本人修改、验证与理解"], [
    ["1", "设计校园停车位监测的 JSON 协议：含 device_id、seq、timestamp、payload，支持 telemetry/heartbeat/command/ack 与离线、去重", "给出四类消息字段、状态取值与 15 s 离线 / 60 s 超时阈值", "采纳并写入 ParkingCore/parkingprotocol.h；用模拟器与假设备验证去重、离线告警"],
    ["2", "QTcpServer 多客户端 + 子线程解析的 Qt 写法，说明对象属于哪个线程", "ServerWorker + moveToThread + Qt::QueuedConnection；锁内拷贝快照、锁外投递", "改成每连接一个 QThread；自己补了断开去重（removeOne）和线程退出清理"],
    ["3", "QWidget 自绘 3 区×8 车位平面图，状态配色、点击命中怎么做", "paintEvent + QPainter + QHash<QString,QRectF> 命中测试，发 spotClicked", "调整配色（绿/红/橙/灰）、加选中蓝框与推荐虚线框/★"],
    ["4", "Qt Charts 画实时占用率曲线，X 轴时间、Y 轴 0–100%", "QChartView + QLineSeries + QDateTimeAxis + QValueAxis", "限制 400 点、固定 Y 范围，加每 3 s 的采样定时器"],
    ["5", "Qt 6.11 下 QSortFilterProxyModel 过滤怎么写", "给出 invalidateFilter 的写法", "编译出现弃用警告 → 自己查头文件改为 begin/endFilterChange，构建 0 警告"],
], [0.8, 4.0, 4.3, 5.9], fs=8)
CAPTION("表 4-2 关键 Prompt 与使用过程（≥3 条）")

H2("4.3 AI 生成代码审查与问题分析")
P("问题 1：QSortFilterProxyModel 过滤 API 被弃用", bold=True)
P("涉及文件 / 函数：ParkingMonitor/spottablemodel.cpp 的 SpotFilterProxy::setAreaFilter / setStateFilter。"
  "AI 给出的过滤写法调用 invalidateFilter()，Qt Creator 的“问题”面板提示："
  "“'void QSortFilterProxyModel::invalidateFilter()' is deprecated: Use begin/endFilterChange() instead [-Wdeprecated-declarations]”。"
  "定位：查 Qt 6.11 头文件 qsortfilterproxymodel.h，确有 beginFilterChange() / endFilterChange(Directions = Direction::Both)，"
  "说明 Qt 6.10 起改为成对调用。修改：两份 setter 改为 if (m_area == area) return; beginFilterChange(); m_area = area; endFilterChange();"
  "（用 #if QT_VERSION 保留旧版兼容分支）。重新编译后 0 警告，过滤功能仍正常；提交 3531b30。")
P("问题 2：程序退出时 ASSERT failure “Called object is not of the correct type”", bold=True)
P("现象：自检截图运行退出时，控制台出现 ASSERT failure in MainWindow: “Called object is not of the correct type "
  "(class destructor may have already run)” 并异常退出。定位：~MainWindow 中调用 m_server->stopServer()，"
  "stopServer() emit clientCountChanged(0)，该信号仍连接着已经进入析构的 MainWindow::onClientCountChanged，"
  "于是 Qt 在信号调用时断言。修改：析构里先 m_server->disconnect(this) 断开本对象的所有信号连接，再 stopServer()。"
  "同时修掉另一个问题：Database::close() 先 QSqlDatabase::removeDatabase() 时仍持有 m_db 引用，"
  "报 “connection 'parking_db' is still in use”；改为先 m_db = QSqlDatabase() 释放引用再 remove，"
  "并把 m_db->close() 放在删除对象之前。修改后退出 exit code 0、无断言、无警告。")
P("问题 3：模拟器 stdin 线程调用私有成员函数", bold=True)
P("AI 最初在 main.cpp 用 QMetaObject::invokeMethod 按名字调用 ParkingSimulator::handleLine，但它是 private 非 slot，"
  "moc 找不到（编译报 “not declared” 失败）。修改：把 handleLine 声明为 public slot，并用 lambda 捕获调用，"
  "后台 std::thread 读 std::cin 后通过队列连接投递到主线程，避免阻塞 Qt 事件循环。")

H2("4.4 本人对关键代码的理解")
P("以 MainWindow::applyTelemetry 为例：输入是一个 QJsonObject。先检查 device_id 是否属于登记的 24 个车位，"
  "再比较 seq 与保存的 lastSeq，seq≤lastSeq 就 return 并写日志；然后校验 payload.state 必须是 free/occupied/reserved 之一。"
  "校验通过后更新 SpotInfo：occupied 时记 occupiedSince，reserved 时记 reservedUntil；状态与上次不同时 addEvent 写 event 表。"
  "边界条件包括：节点第一次上报时 online 由 false 变 true；状态没变不写事件；离线后再次上报会恢复在线并重置 offlineAlarmed。"
  "最后 saveSpot 写 spot 表并 refreshAll() 统一刷新平面图、Model/View 模型与统计。")
P("另外，ParkingServer::sendToAll 的要点是“锁内只拷贝快照、锁外再投递”：如果持锁时跨线程直接调用 worker->sendJson()，"
  "既会让锁持有时间变长，也可能在错误的线程里操作 socket。用 QMetaObject::invokeMethod(..., Qt::QueuedConnection) 投递后，"
  "写操作就在该 worker 自己的线程里执行，跨线程通信才安全。")

# =====================================================================
H1("五、课程设计总结")
P("本次课程设计完成了一个可运行的 Qt 桌面端校园停车位状态监测与引导系统：独立模拟器进程以 TCP + JSON 上报 24 个车位状态，"
  "监测端完成接入解析、平面图展示、统计与引导、SQLite 持久化、告警、预约命令应答与 Qt Charts 占用率曲线，"
  "共使用 Qt Widgets、Qt Network、Qt SQL、Qt Charts 与 QThread/QMutex 等模块。")
P("最主要的难点在通信链路：要同时处理 TCP 粘包/半包、消息序号去重、离线超时和命令应答。"
  "通过 QDataStream 的 startTransaction/commitTransaction 读整帧、每连接一个 worker 线程、"
  "主线程集中更新状态并用 QTimer 做超时检查，把问题拆成了可控的几层。调试中还遇到了退出时的析构断言、"
  "removeDatabase 仍被引用、Qt 6.11 弃用过滤 API 等真实问题，都是通过读 Qt 头文件、看控制台警告定位并修复的。")
P("AI 辅助开发让我更快得到代码框架，但也发现 AI 给出的“能跑”的代码不一定是线程安全的："
  "持锁跨线程写 socket、stdin 线程访问私有槽、弃用的 API，都需要自己审查并用编译警告、运行日志和测试去验证。"
  "后续可以继续加入车位预约超时的提醒、数据导出 CSV 以及更细的区域统计。")

doc.save(OUT)
print("saved", OUT)
