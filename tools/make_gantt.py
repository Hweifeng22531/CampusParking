# -*- coding: utf-8 -*-
"""生成 CampusParking 开发计划甘特图（xlsx）"""
import datetime as dt
import os

from openpyxl import Workbook
from openpyxl.styles import Alignment, Border, Font, PatternFill, Side
from openpyxl.utils import get_column_letter

START = dt.date(2026, 12, 23)
END = dt.date(2026, 12, 31)

TASKS = [
    ("1 需求与方案设计", "1.1", "明确校园停车场景、核心功能与功能边界", dt.date(2026, 12, 23), dt.date(2026, 12, 23), "需求说明", "开始写报告 1.1/1.2"),
    ("1 需求与方案设计", "1.2", "设计 JSON 协议（telemetry/heartbeat/command/ack）", dt.date(2026, 12, 23), dt.date(2026, 12, 23), "parkingprotocol.h", "24 个车位、状态枚举、超时常量"),
    ("1 需求与方案设计", "1.3", "搭 subdirs 工程骨架（Core/Simulator/Monitor）", dt.date(2026, 12, 23), dt.date(2026, 12, 23), "可编译工程", "ParkingCore 为公共协议"),
    ("2 模拟器与通信", "2.1", "独立模拟器：24 节点状态机、心跳、命令应答", dt.date(2026, 12, 23), dt.date(2026, 12, 23), "ParkingSimulator", "offline/online/occupy/leave/reserve 控制台命令"),
    ("2 模拟器与通信", "2.2", "监测端 TCP 服务器 + 每连接 QThread + 事务拆帧", dt.date(2026, 12, 23), dt.date(2026, 12, 24), "parkingserver/ serverworker", "QDataStream::Qt_5_12 读整帧"),
    ("2 模拟器与通信", "2.3", "JSON 解析、seq 去重、离线超时与超时占用告警", dt.date(2026, 12, 24), dt.date(2026, 12, 24), "applyTelemetry/ onTick", "15s 离线，60s 超时占用"),
    ("3 界面与持久化", "3.1", "自绘车位平面图、引导信息、详情、预约", dt.date(2026, 12, 24), dt.date(2026, 12, 24), "ParkingMapWidget", "4 种颜色 + 推荐虚线框"),
    ("3 界面与持久化", "3.2", "SQLite 5 张表：spot/event/alarm/command_log/stat", dt.date(2026, 12, 24), dt.date(2026, 12, 24), "database.* parking.db", "重启后恢复上次状态"),
    ("3 界面与持久化", "3.3", "车位列表 Model/View + 过滤；告警页；通信日志页", dt.date(2026, 12, 24), dt.date(2026, 12, 25), "SpotTableModel/FilterProxy", "QTableView + 代理模型"),
    ("3 界面与持久化", "3.4", "Qt Charts 占用率趋势曲线 + 最近事件表", dt.date(2026, 12, 25), dt.date(2026, 12, 25), "QChartView/ QLineSeries", "每 3 秒采样"),
    ("4 测试与修复", "4.1", "无界面联调：24 车位/心跳/离线/超时告警/stat", dt.date(2026, 12, 25), dt.date(2026, 12, 25), "测试记录", "已验证通过（24 行 spot、48 条 event 等）"),
    ("4 测试与修复", "4.2", "GUI 实测与异常测试 T01–T08（含非法 JSON/重复 seq）", dt.date(2026, 12, 25), dt.date(2026, 12, 26), "测试记录表", "至少 5 条测试用例"),
    ("4 测试与修复", "4.3", "修复 bug（析构断言、removeDatabase 等）", dt.date(2026, 12, 26), dt.date(2026, 12, 26), "fix 提交", "已有 2 个 AI 问题案例"),
    ("5 文档与交付", "5.1", "README / 协议说明 / AI 使用记录整理", dt.date(2026, 12, 27), dt.date(2026, 12, 27), "文档", "≥3 条 Prompt、≥2 个问题分析"),
    ("5 文档与交付", "5.2", "课程设计报告（按 03 模板五章，6–10 页）", dt.date(2026, 12, 27), dt.date(2026, 12, 29), "课程设计报告.docx", "含 3–5 张核心截图"),
    ("5 文档与交付", "5.3", "Release 构建 + windeployqt 依赖 + 源码 zip", dt.date(2026, 12, 29), dt.date(2026, 12, 30), "Release 可执行程序", "windeployqt 打包"),
    ("5 文档与交付", "5.4", "演示视频录制（3–5 分钟含解说）与最终提交", dt.date(2026, 12, 30), dt.date(2026, 12, 31), "演示视频 mp4 / 汇总 zip", "先录屏后补报告截图"),
]

DONE = {"1.1", "1.2", "1.3", "2.1", "2.2", "2.3", "3.1", "3.2", "3.3", "3.4", "4.1", "4.2", "4.3", "5.1", "5.2", "5.3"}

wb = Workbook()
ws = wb.active
ws.title = "开发计划甘特图"

thin = Side(style="thin", color="BFBFBF")
border = Border(left=thin, right=thin, top=thin, bottom=thin)

# 标题
ws["A1"] = "《校园停车位状态监测与引导系统》开发计划（CampusParking · 2026 秋季课程设计 · 题目 30）"
ws["A1"].font = Font(size=14, bold=True)
ws.merge_cells("A1:R1")
ws["A2"] = "计划开始：2026-12-23　截止：2026-12-31　负责人：胡炜烽（学生本人）　进度：绿色已完成（截至 12-26），橙色待做（剩演示视频）"
ws["A2"].font = Font(size=10, color="555555")
ws.merge_cells("A2:R2")

headers = ["阶段", "编号", "任务名称", "开始日期", "完成日期", "预计天数", "负责人", "进度", "阶段成果", "备注"]
for ci, h in enumerate(headers, start=1):
    c = ws.cell(row=4, column=ci, value=h)
    c.font = Font(bold=True, color="FFFFFF")
    c.fill = PatternFill("solid", fgColor="1F4E79")
    c.alignment = Alignment(horizontal="center", vertical="center", wrap_text=True)
    c.border = border

day_col0 = len(headers) + 1  # 11 -> K
ndays = (END - START).days + 1
for i in range(ndays):
    day = START + dt.timedelta(days=i)
    col = day_col0 + i
    c = ws.cell(row=4, column=col, value=day.strftime("%m-%d") + "\n" + "周" + "一二三四五六日"[day.weekday()])
    c.font = Font(bold=True, color="FFFFFF", size=9)
    c.fill = PatternFill("solid", fgColor="1F4E79")
    c.alignment = Alignment(horizontal="center", vertical="center", wrap_text=True)
    c.border = border

row = 5
for i, (phase, code, name, st, en, output, note) in enumerate(TASKS, start=1):
    done = code in DONE
    vals = [phase, code, name, st.strftime("%Y-%m-%d"), en.strftime("%Y-%m-%d"),
            (en - st).days + 1, "学生本人", "100%" if done else "0%", output, note]
    for ci, v in enumerate(vals, start=1):
        c = ws.cell(row=row, column=ci, value=v)
        c.border = border
        c.font = Font(size=9)
        c.alignment = Alignment(vertical="center", wrap_text=(ci in (3, 9, 10)), horizontal="center" if ci in (2, 4, 5, 6, 7, 8) else "left")
    # 进度颜色
    ws.cell(row=row, column=8).fill = PatternFill("solid", fgColor="C6EFCE" if done else "FCE4D6")
    for j in range(ndays):
        day = START + dt.timedelta(days=j)
        c = ws.cell(row=row, column=day_col0 + j)
        c.border = border
        if st <= day <= en:
            c.fill = PatternFill("solid", fgColor="2E75B6" if done else "F4B183")
        else:
            c.fill = PatternFill("solid", fgColor="F2F2F2")
    row += 1

# 图例
ws.cell(row=row + 1, column=1, value="图例：").font = Font(bold=True)
lg1 = ws.cell(row=row + 1, column=2, value="已完成")
lg1.fill = PatternFill("solid", fgColor="2E75B6")
lg1.font = Font(color="FFFFFF")
lg2 = ws.cell(row=row + 1, column=4, value="计划中")
lg2.fill = PatternFill("solid", fgColor="F4B183")

widths = [16, 6, 40, 12, 12, 8, 9, 7, 22, 30]
for i, w in enumerate(widths, start=1):
    ws.column_dimensions[get_column_letter(i)].width = w
for i in range(ndays):
    ws.column_dimensions[get_column_letter(day_col0 + i)].width = 7.5
ws.row_dimensions[4].height = 34
for r in range(5, row):
    ws.row_dimensions[r].height = 30
ws.freeze_panes = "D5"

out = r"C:\Users\22531\AI\QT\CampusParking\docs\开发计划甘特图.xlsx"
os.makedirs(os.path.dirname(out), exist_ok=True)
wb.save(out)
print("saved", out, "tasks", len(TASKS))
