# 殷天武 · 中英对照讲稿

## 我讲的 PPT 页码：**16–21**（共 6 页，约 165 秒 ≈ 2.8 分钟）

| PPT 页码 | 这一页讲什么 | 时长 |
|---|---|---|
| **第 16 页** | GitHub 的故事 | ~35 秒 |
| **第 17 页** | PR #24 评审 | ~35 秒 |
| **第 18 页** | AI 的位置 | ~35 秒 |
| **第 19 页** | 数字总表 | ~10 秒 |
| **第 20 页** | 局限 | ~20 秒 |
| **第 21 页** | 下一步 | ~30 秒 |

时钟：6:15–11:15 ｜ 上台说英文，中文用于理解和排练。

---

## 第 16 页 · GitHub 的故事 · 讲者：殷天武

**【中】**

谢谢鲁沛涵。最后一幕先讲我们怎么协作，演示留在最后。四个人怎么把这件事做成。56 个 PR，零次直推主分支。分支名带作者角色，r2-cloud、r4-report，回看记录，谁做的什么一目了然。组员的 PR 用本人账号提交，负责人只评审和合并。主分支的规则集强制每次合并都要一个 approve，包括负责人自己的 PR。

**【EN】**

Thank you, Lu Peihan. The last act covers how we worked together first; the live demo comes at the very end. How four people built this together. 56 PRs, zero direct pushes to main. Branch names carry the author's role, r2-cloud, r4-report, so anyone can see who owned what. Members submit their own PRs. The lead only reviews and merges. And the branch ruleset enforces an approving review on every merge, including the lead's own.

---

## 第 17 页 · PR #24 评审 · 讲者：殷天武

**【中】**

看一次完整的评审。这是我提交实验报告的那个 PR。评审发现四处模板偏差：自评表形态和官方模板对不上、分节横线缺失、封面名单缺失、页脚域丢失。我在同一个分支上全部修完，再次评审通过，然后才合并。

今天各位拿到的报告，就是那次对话改出来的版本。整个过程在 GitHub 上公开可查。

**【EN】**

Here's one review, end to end. This is the PR where I submitted the experiment report. The review found four template violations: the self-assessment form didn't match the official template, section dividers were missing, the cover roster was missing, and the page footer field was lost. I fixed everything on the same branch, a second review passed, and only then did it merge.

The report you have today is the version that conversation produced. The whole exchange is public on GitHub.

---

## 第 18 页 · AI 的位置 · 讲者：殷天武

**【中】**

最后如实交代 AI 的位置。我们大量使用了 AI。固件草稿、参数化脚本、审计报告初稿、文案，都有 AI 参与。56 个 PR 里 42 个来自负责人的账号。

但每一个标定值、每一个阈值、做什么不做什么、每一次合并，都是人决定的。第二幕那两个 bug 是人跑审计抓出来的，不是 AI。同一套纪律也抓过 AI 的错。

为什么主动讲？因为藏着掖着过不了提问。这门课叫 Project Work，交付物是一个能跑的系统和一个诚实的过程。

**【EN】**

Last, where AI fits, honestly. We used it heavily. Firmware drafts, parametric scripts, audit report drafts, copywriting. 42 of the 56 PRs came from the lead's account.

But every calibration value, every threshold, every merge: human. The two bugs in act two were caught by human-run audits, not AI. The same discipline caught AI's mistakes too.

Why say this? Because hiding it doesn't survive questions. This course is Project Work. The deliverable is a working system and an honest process.

---

## 第 19 页 · 数字总表 · 讲者：殷天武

**【中】**

如果只记一页，记这页。每个数字、什么含义、怎么测的，都在上面。

**【EN】**

If you remember one slide, make it this one. Every number, what it means, and how it was measured.

---

## 第 20 页 · 局限 · 讲者：殷天武

**【中】**

三件我们知道不对的事。光通道夜间失明，修复方案已定。土壤读数随温度漂移，没有补偿，已记录。接线是原型级，面包板的接触可靠性不如 PCB。每一条在报告里都有具名的修复方案。

**【EN】**

Three things we know are wrong. The light channel is blind at night, fix identified. Soil readings drift with temperature, no compensation, documented. The wiring is prototype-grade, breadboard contact is less reliable than PCB. Every one has a named fix in the report.

---

## 第 21 页 · 下一步 · 讲者：殷天武

**【中】**

下一步三条。换 BH1750 光照传感器，约 10 块钱，一个下午。加土壤温度补偿，只改固件，数据已经收好了。面包板换焊接轨，再开 OTA，约 20 块钱。优先级按"在真实家庭里什么会先坏"排，不按什么好玩排。

讲到这里，是该让机器自己说话的时候了。鲁沛涵，刘俊博，现场演示。

**【EN】**

Three next steps. Swap in a BH1750 light sensor, about ten yuan, one afternoon. Add soil temperature compensation, firmware only, the data is already collected. Replace the breadboard with soldered rails and enable OTA, about twenty yuan. Priorities ordered by what would fail first in a real home, not by what's fun.

And now it's time to let the machine speak for itself. Lu Peihan, Liu Junbo, live demo.

---
