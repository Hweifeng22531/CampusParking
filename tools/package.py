# -*- coding: utf-8 -*-
"""打包交付物：release zip、源码 zip（含 .git）、拷贝报告。"""
import os
import shutil
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # CampusParking
OUT = os.path.join(os.path.dirname(ROOT), "交付")
NAME = "2024414290212-胡炜烽-校园停车位状态监测与引导系统"
os.makedirs(OUT, exist_ok=True)

# 1) release zip（exe + Qt 运行库 + 插件）
rel = os.path.join(ROOT, "release")
out_exe = os.path.join(OUT, NAME + "-可执行程序.zip")
with zipfile.ZipFile(out_exe, "w", zipfile.ZIP_DEFLATED) as z:
    for root, dirs, files in os.walk(rel):
        for f in files:
            p = os.path.join(root, f)
            z.write(p, os.path.relpath(p, rel))
print("exe zip:", out_exe, os.path.getsize(out_exe))

# 2) 源码 zip：工作区源码 + docs + tools + .git 目录（要求“建议保留 .git 目录”）
#    排除 build/ release/ .qtcreator/ 及运行时数据
out_src = os.path.join(OUT, NAME + "-源代码.zip")
SKIP_TOP = {"build", "release", ".qtcreator", ".tmp"}
if os.path.exists(out_src):
    os.remove(out_src)
with zipfile.ZipFile(out_src, "w", zipfile.ZIP_DEFLATED) as z:
    for root, dirs, files in os.walk(ROOT):
        relroot = os.path.relpath(root, ROOT)
        top = "" if relroot == "." else relroot.split(os.sep)[0]
        if top in SKIP_TOP or top.startswith("build"):
            dirs[:] = []
            continue
        for f in files:
            if f in ("parking.db", "parking.db-wal", "parking.db-shm"):
                continue
            p = os.path.join(root, f)
            z.write(p, os.path.join(NAME, os.path.relpath(p, ROOT)))
print("src zip:", out_src, os.path.getsize(out_src))

# 3) 报告拷贝
rep = os.path.join(ROOT, "docs", NAME + "-课程设计报告.docx")
if os.path.exists(rep):
    shutil.copy2(rep, os.path.join(OUT, NAME + "-课程设计报告.docx"))
    print("report copied")
