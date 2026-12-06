# -*- coding: utf-8 -*-
"""答辩讲稿生成器：23 页中英对照，前叙后数。源数据在此，可改可重建。"""
import pathlib, re

OUT = pathlib.Path(__file__).parent / "讲稿_中英对照.md"

PAGE_TITLE = {1:"封面 · 开场",2:"团队 · 四个角色",3:"目录 · 三幕",4:"我们造了什么",5:"五态状态机",6:"硬件与成本",
              7:"标定 · 决定一切的线",8:"Bug 一 · 连浇计数器",9:"Bug 二 · 33 秒盲窗",10:"教训",11:"68 小时长跑",
              12:"如实的失败",13:"手机控制 + 网页兜底",14:"3D 打印的身体",15:"为什么要自己造",16:"GitHub 的故事",17:"PR #24 评审",18:"AI 的位置",19:"数字总表",20:"局限",21:"下一步",
              22:"现场演示（放最后）",23:"谢谢"}
# (页码, 讲者, 中文, 英文)
EN_NAME = {"刘俊博": "LIU Junbo", "周明希": "ZHOU Mingxi", "鲁沛涵": "LU Peihan",
           "殷天武": "YIN Tianwu", "鲁沛涵（刘俊博上台操作手机，不说词）": "LU Peihan (LIU Junbo operates the phone, silent)"}
SLIDES = __import__("json").load(open(pathlib.Path(__file__).parent / "_slides_data.json", encoding="utf-8"))
for _i, _s in enumerate(SLIDES):
    SLIDES[_i] = tuple(_s)


# 评委可能问的 10 个问题（不念，备用）
QA = [
("为什么用 AI 还要强调人测？", "AI 写代码很快，但它给的数据不能信。标定第一次就是按 AI 建议的'空气/水'做的，结果真干土读 40% 永不浇水。从那以后每个数字都要我们自己测过才写进固件。"),
("68 小时里为什么重启了三次？", "充电宝供电，电不够了换一个。三次都是这个原因。最长单段连续 53.12 小时。"),
("土壤通道那次失效，怎么确定不是传感器坏了？", "换了备用探头，读数还是异常，排除探头。绕开面包板直连 ESP32，读数立刻恢复，锁定面包板。现在机器上插的就是当时那支探头，还在正常工作。"),
("连浇上限那个 bug 为什么三周没发现？", "因为触发条件太苛刻：要连续六轮浇完还干。真实植物很少走到那一步。我们是主动做状态机模拟才发现的，不是等它发作。"),
("面包板那么不可靠，为什么不一开始就用 PCB？", "课程周期里面包板是原型阶段最快的方式。现在已列入下一步：换焊接轨。这也是我们如实列出的局限之一。"),
("3D 打印件改了几版？", "传感器支架、水泵座、水箱盖都翻过版。全部参数化脚本生成，改尺寸就是改参数重跑，不手改 STL。"),
("巴法云如果倒闭了怎么办？", "机器不受影响，自动浇水完全本地运行。云只是远程看的入口之一。还有局域网兜底页和机上 OLED，两个不依赖云的入口。"),
("为什么阈值是 15%？", "实测确定的。低于这个值植物开始缺水，高于就有泡根风险。多次试验后冻结为固件常量。"),
("团队四个人贡献怎么分的？", "56 个 PR：负责人账号 42 个，R4 文档 8 个，R2 上云 5 个，R3 打印 1 个。但 PR 数不等于工作量，R3 的打印日志是逐件记录的。"),
("如果重新做一次，会改什么？", "第一，一开始就用真干土标定，不走空气/水那条弯路。第二，面包板换焊接轨，土壤通道那次失效就不会发生。第三，加 OTA，修 bug 不用插 USB 线。"),
]


def build():
    lines = ["# 答辩讲稿 · 中英对照（23 页 · 20 分钟）", "",
             "> **用法**：每页先【中】后【EN】，两种语言都是上台能直接念的口语，不是互译。",
             "## 讲者与页码速查", "",
             "| 讲者 | PPT 页码 | 页数 | 时长 | 时钟 |", "|---|---|---|---|---|",
             "| **刘俊博** | **01–09**；**22 页上台举手机操作，不说词** | 9 | 3 分钟 | 0:45–3:30 |",
             "| **周明希** | **10–13** | 4 | 3 分钟 | 3:30–5:30 |",
             "| **鲁沛涵** | **14–15** + **22**（演示，独讲）+ **23**（收尾，独讲） | 4 | 3 分钟，含现场演示与收尾 | 5:30–6:30 / 11:30–12:45 |",
             "| **殷天武** | **16–21** | 6 | 3 分钟 | 6:30–11:30 |",
             "", "演示在最后（第 22 页），第 22–23 页鲁沛涵独讲，刘俊博上台操作手机不开口。每个人的详细稿：`讲稿_对照_LIU.md` / `_ZHOU.md` / `_LU.md` / `_YIN.md`", "",
             "> **时钟**：第一幕 0:45–3:30 ｜第二幕 3:30–5:30 ｜第三幕 5:30–12:30 ｜每人 ≤3 分钟", ""]
    for n, who, cn, en in SLIDES:
        lines.append(f"## Slide {n:02d} · 讲者：{who}")
        lines.append("")
        lines.append("**【中】**")
        lines.append("")
        lines.append(cn.strip())
        lines.append("")
        lines.append("**【EN】**")
        lines.append("")
        lines.append(en.strip())
        lines.append("")
        lines.append("---")
        lines.append("")
    lines.append("## 评委可能问的 10 个问题（备用，不念）")
    lines.append("")
    for i, (q, a) in enumerate(QA, 1):
        lines.append(f"**{i}. {q}**")
        lines.append("")
        lines.append(a)
        lines.append("")
    OUT.write_text("\n".join(lines), encoding="utf-8")

    # 自查
    s = OUT.read_text(encoding="utf-8")
    issues = []
    # 英文段里的中文（除人名/品牌/页标题行）
    for m in re.finditer(r'\*\*【EN】\*\*\n\n(.*?)\n\n---', s, re.S):
        en = m.group(1)
        cjk = re.findall(r'[\u4e00-\u9fff]{2,}', en)
        if cjk:
            issues.append(f"EN段含中文: {cjk[:3]}")
    # 重复句
    for n, who, cn, en in SLIDES:
        for txt, lang in ((cn, "CN"), (en, "EN")):
            sents = [x.strip() for x in re.split(r'[.。!！?\n]', txt) if len(x.strip()) > 12]
            dup = {x for x in sents if sents.count(x) > 1}
            if dup:
                issues.append(f"S{n:02d} {lang} 重复句: {list(dup)[:1]}")
    # 总词数
    en_words = sum(len(re.findall(r"[A-Za-z']+", en)) for _, _, _, en in SLIDES)
    cn_chars = sum(len(re.findall(r'[\u4e00-\u9fff]', cn)) for _, _, cn, _ in SLIDES)
    print(f"EN {en_words} words ≈ {en_words/140:.1f} min @140wpm | CN {cn_chars} 字 ≈ {cn_chars/240:.1f} min @240字/min")
    print(f"slides: {len(SLIDES)} | QA: {len(QA)}")
    print("issues:", len(issues))
    for i in issues[:10]:
        print("  ⚠", i)

CN_NAMES = {1:"01_cover",2:"02_team",3:"03_agenda",4:"04_what",5:"05_how",6:"06_hardware",7:"07_calib",
            8:"08_bug1",9:"09_bug2",10:"10_lesson",11:"11_68h",12:"12_fail",13:"13_cloud",14:"14_3d",
            15:"15_vs",16:"16_gh_story",17:"17_gh_review",18:"18_gh_ai",19:"19_numbers",
            20:"20_limit",21:"21_next",22:"22_live",23:"23_thanks"}
EN_NAMES = dict(CN_NAMES)  # EN 项目已标准化文件名，与 CN 一致

def write_notes():
    """PPT 备注栏：每页首行加【讲者】标签。"""
    # notes 写进仓库内的 deck_src/（PPT 源工程），不再依赖 gitignore 的 output/
    root = pathlib.Path(__file__).parent / "deck_src"
    cn_dir, en_dir = root / "cn" / "notes", root / "en" / "notes"
    why_path = pathlib.Path(__file__).parent / "_why_notes.json"
    WHY = __import__("json").loads(why_path.read_text(encoding="utf-8")) if why_path.exists() else {}
    for n, who, cn, en in SLIDES:
        w = WHY.get(str(n), "")
        why_cn = f"（本页目的：{w.replace('为什么讲：','')}）\n" if w else ""
        (cn_dir / f"{CN_NAMES[n]}.md").write_text(f"【讲者：{who} · Slide {n:02d}】\n{why_cn}{cn.strip()}\n", encoding="utf-8")
        (en_dir / f"{EN_NAMES[n]}.md").write_text(f"[SPEAKER: {EN_NAME[who]} · Slide {n:02d}]\n{en.strip()}\n", encoding="utf-8")
    print("notes written with speaker tags")

if __name__ == "__main__":
    build()
    write_notes()
