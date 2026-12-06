# 答辩演示 v2 · 目录说明

> 2026-12-04 答辩已使用。本目录是**最终版**，答辩后归档，一般不再改动。
> 项目现状 → `docs/当前状态.md`

## 成品（直接用）

| 文件 | 说明 |
|---|---|
| `智能花房养护站_答辩演示_v2_中文_可编辑.pptx` | 中文版 PPT，23 页，**备注栏含讲稿 + 讲者标签 + 走位提示** |
| `智能花房养护站_答辩演示_v2_可编辑.pptx` | 英文版 PPT，23 页，备注栏含英文讲稿 |
| `…_中文_PowerPoint导出.pdf` / `…_PowerPoint导出.pdf` | 上面两份的 PDF 导出 |
| `讲稿_中英对照.md` | 总稿：23 页，每页【中】【EN】+ 讲者与页码速查表 + 10 条 Q&A |
| `讲稿_对照_LIU.md` / `_ZHOU.md` / `_LU.md` / `_YIN.md` | 四人分稿，头部有"我讲的 PPT 页码"表 |
| `答辩QA手册_中英对照.md` | 15 道评委可能问的问题，中英对照，附"可追问"提示 |

## 源文件（要改稿改这里，不要直接改 .md）

```
_slides_data.json   ← 23 页讲稿数据，唯一真相源
_why_notes.json     ← 周明希的"本页目的"批注
_build_script.py    ← 读取上面两个，生成 讲稿_中英对照.md + PPT 备注栏
```

改完跑：`python _build_script.py`（自动生成总稿 + 把备注写进 `deck_src/*/notes/`，并检查中英混杂 / 重复句）。
四人分稿 `讲稿_对照_*.md` 是从同一个 json 手动生成的，改了 json 要重新生成。

## PPT 源工程：`deck_src/`

```
deck_src/
├── cn/   svg_output/（23 个 SVG）  notes/（讲稿备注）  images/  icons/
└── en/   同上
```

- SVG 是 PPT 的真正源，纯矢量，用 ppt-master 的 `svg_to_pptx.py --with-notes` 导出成 pptx
- `images/bemfa_console.png` 已打码（遮住 MQTT 主题名）
- 导出命令的**工作目录要是 `deck_src/cn/` 或 `deck_src/en/`**，脚本按相对路径找 SVG

**重新导出 pptx 的完整步骤**（在 `deck_src/cn/` 或 `deck_src/en/` 下）：
```bash
SK=~/.workbuddy/skills/ppt-master/scripts
python $SK/svg_quality_checker.py . --quick-generate --canonical-authoring --stage final   # 必须先跑，否则下一步报 not-provided
python $SK/svg_to_pptx.py . --quick-generate --with-notes                                 # 产物在 exports/，已 gitignore
```
每次导出会自动往 `backup/` 备份一份 SVG（已 gitignore）——**不清理会无限长大**，`output/` 曾经因此长到 280MB。

`make_chart_48h.py` 生成第 11 页的 68h 曲线图（读 `outputs/素材/素材整理_2026-11-22/48h全量.csv`，写出和仓库里 `chart-48h.png` 字节一致的图）。

## 分工与页码（最终版）

| 讲者 | 页码 | 备注 |
|---|---|---|
| 刘俊博 | 01–09 | 3 分钟 |
| 周明希 | 10–13 | 约 1.9 分钟（他自己的稿） |
| 鲁沛涵 | 14–15, 22, 23 | 含演示与收尾，独讲 |
| 殷天武 | 16–21 | 约 2.7 分钟 |
| 刘俊博 | 22 | 上台举手机点浇水，**不说词** |

## `_归档旧稿/`

12-03 的单语讲稿和旧命名导出，**内容过时，勿用**。里面有 README 说明了过时点。

## 已知口径问题

- PPT 第 20 页（英文版第 19 页）"250 ml / 7.80 s / 波动 <0.5%"是**估算值**，页面未标"估算"（领导 12-06 确认）。答辩已过，未改。
