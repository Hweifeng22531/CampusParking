# -*- coding: utf-8 -*-
"""把 release/ 目录和 git HEAD 源码各打一个 zip 到 上级目录的“交付”文件夹。"""
import os
import subprocess
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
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

# 2) 源码 zip（git archive，只含已提交文件）
out_src = os.path.join(OUT, NAME + "-源代码.zip")
subprocess.run(["git", "-C", ROOT, "archive", "--format=zip", "-o", out_src, "HEAD"], check=True)
print("src zip:", out_src, os.path.getsize(out_src))

# 3) 报告拷贝
import shutil
rep = os.path.join(ROOT, "docs", NAME + "-课程设计报告.docx")
if os.path.exists(rep):
    shutil.copy2(rep, os.path.join(OUT, NAME + "-课程设计报告.docx"))
    print("report copied")
