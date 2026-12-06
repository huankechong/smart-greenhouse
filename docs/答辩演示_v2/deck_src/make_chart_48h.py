# 已从 output/deck_v2_drafts/ 迁入仓库（2026-12-06）。生成 PPT 第 11 页「68h 曲线」用的 chart-48h.png。
# 运行：cd docs/答辩演示_v2/deck_src && python make_chart_48h.py
# -*- coding: utf-8 -*-
"""48h 曲线英文重绘 · 深蓝图配色，直接嵌入 deck 第 12 页。
数据：48h全量.csv（sec,soil_pct,lux,temp,hum,state,level；4 段以 #BOOT 分隔）"""
import csv, pathlib, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager

CSV = pathlib.Path(__file__).resolve().parent.parent.parent.parent / "outputs/素材/素材整理_2026-11-22/48h全量.csv"
OUT = pathlib.Path(__file__).resolve().parent / "en/images/chart-48h.png"

BG      = "#0E2A47"   # blueprint deep blue
PANEL   = "#12325A"
INK     = "#FFFFFF"
DIM     = "#7FA8CE"
SOIL    = "#E8835C"   # ochre
LUX     = "#FFD9A0"   # gold
TEMP    = "#7AD6A8"   # green
RED     = "#E88A7A"

seg_rows, cur = [], []
total_h_cap = 71.8          # 最后一段只画到 71.8h（其后为修板瞬间的野值）
for line in open(str(CSV), encoding="utf-8", errors="ignore"):
    line = line.strip()
    if line == "#BOOT":
        if cur: seg_rows.append(cur); cur = []
        continue
    if not line or line.lower().startswith("sec,"): continue
    parts = line.split(",")
    if len(parts) < 7: continue
    try:
        sec, soil, lux, temp = int(parts[0]), float(parts[1]), float(parts[2]), float(parts[3])
    except ValueError:
        continue
    cur.append((sec, soil, lux, temp))
if cur: seg_rows.append(cur)

# 累计时间轴（段间留 2h 空隙以显示重启）
GAP = 2.0
t_soil, t_lux, t_temp, x_off = [], [], [], 0.0
boot_marks, seg_spans = [], []
for rows in seg_rows:
    h0 = x_off
    for sec, soil, lux, temp in rows:
        h = x_off + sec / 3600.0
        if h > total_h_cap: continue          # 修板瞬间的野值尾段不入图（CSV 保留）
        t_soil.append((h, soil)); t_lux.append((h, min(lux, 4095))); t_temp.append((h, temp))
    x_off += rows[-1][0] / 3600.0 + GAP
    seg_spans.append((h0, x_off - GAP))
    boot_marks.append(x_off - GAP / 2)
total_h = x_off - GAP

font_props = dict(family="Segoe UI", weight="bold")
fig = plt.figure(figsize=(19.2, 10.8), dpi=100)
fig.patch.set_facecolor(BG)
ax = fig.add_axes([0.055, 0.14, 0.90, 0.66])
ax.set_facecolor(PANEL)

# 有效土壤窗口（0–14.93h）高亮
ax.axvspan(0, 14.93, color="#7AD6A8", alpha=0.07, zorder=1)

ax.plot(*zip(*t_lux),  color=LUX,  lw=1.4, alpha=.85, zorder=3, label="Light (raw, cap 4095)")
ax.plot(*zip(*t_temp), color=TEMP, lw=1.6, alpha=.9,  zorder=4, label="Air temp (°C)")
ax.plot(*zip(*t_soil), color=SOIL, lw=2.2, zorder=5, label="Soil moisture (%)")

# 重启标记：3/4 相邻（间隔 2h），分开标必然重叠 → 相邻归并成一个标签
for i, bm in enumerate(boot_marks, 1):
    ax.axvline(bm, color=RED, lw=1.2, ls=(0, (4, 3)), zorder=2)
groups = []
i = 0
while i < len(boot_marks):
    j = i
    while j + 1 < len(boot_marks) and boot_marks[j + 1] - boot_marks[j] < 3.5: j += 1
    groups.append((boot_marks[i], boot_marks[j], list(range(i, j + 1))))
    i = j + 1
for lo, hi, ks in groups:
    label = "REBOOT " + " · ".join(str(k + 1) for k in ks) if len(ks) > 1 else f"REBOOT {ks[0]+1}"
    ax.text((lo + hi) / 2 - 1.5, 104, label, color=RED, fontsize=13, ha="right", fontweight="bold")

# 失效标注
ax.annotate("Soil channel dies here\n(breadboard GND rail)",
            xy=(14.93, 100), xytext=(21, 66),
            color=RED, fontsize=15, fontweight="bold",
            arrowprops=dict(arrowstyle="->", color=RED, lw=1.6))

# 有效窗标注
ax.text(7.4, 18, "SOIL VALID 14.93 h", color=TEMP, fontsize=14, fontweight="bold", ha="center")
ax.plot([0, 14.93], [14, 14], color=TEMP, lw=1.2)

ax.set_xlim(-1, total_h + 1); ax.set_ylim(-4, 112)
ax.set_xlabel("Elapsed time (hours, cumulative — gaps are reboots)", color=INK, fontsize=17, fontweight="bold", labelpad=10)
ax.set_ylabel("Soil % / Light raw / Temp °C", color=INK, fontsize=17, fontweight="bold")
ax.tick_params(colors=DIM, labelsize=15)
for s in ax.spines.values(): s.set_color(DIM); s.set_alpha(.5)
ax.grid(color="#1C4068", lw=.6, alpha=.8)

leg = ax.legend(loc="lower left", fontsize=15, facecolor=PANEL, edgecolor=DIM, labelcolor=INK, framealpha=.9)

ax.set_title("68-hour field log — the machine kept its own record", color=INK, fontsize=26, fontweight="bold", pad=26, loc="left")
fig.text(0.055, 0.945, "24,533 samples @ 10 s · soil valid first 14.93 h · light/air/water valid throughout",
         color=DIM, fontsize=16)
fig.text(0.055, 0.035, "SOURCE: on-device LittleFS log, exported verbatim · segments joined with 2 h visual gaps at each reboot",
         color=DIM, fontsize=13)

import os; os.makedirs(os.path.dirname(OUT), exist_ok=True)
fig.savefig(str(OUT), facecolor=BG)
print("written:", OUT)
