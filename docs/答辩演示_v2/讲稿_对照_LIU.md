# 刘俊博 · 中英对照讲稿

## 我讲的 PPT 页码：**01–09 + 第 22 页上台操作**（共 10 页，约 185 秒 ≈ 3.1 分钟）

> 第 22 页：自动浇水段你坐座位不动；鲁沛涵说"现在看手动的"时你举手机上台、点浇水、屏幕朝评委停两秒、回座。**全程不说词**

| PPT 页码 | 这一页讲什么 | 时长 |
|---|---|---|
| **第 01 页** | 封面 · 开场 | ~25 秒 |
| **第 02 页** | 团队 · 四个角色 | ~5 秒 |
| **第 03 页** | 目录 · 三幕 | ~5 秒 |
| **第 04 页** | 我们造了什么 | ~10 秒 |
| **第 05 页** | 五态状态机 | ~10 秒 |
| **第 06 页** | 硬件与成本 | ~10 秒 |
| **第 07 页** | 标定 · 决定一切的线 | ~40 秒 |
| **第 08 页** | Bug 一 · 连浇计数器 | ~35 秒 |
| **第 09 页** | Bug 二 · 33 秒盲窗 | ~45 秒 |
| **第 22 页** | 现场演示（最后） | 上台操作，不说词 |

时钟：0:45–3:30 讲；11:30 回来配合演示 ｜ 上台说英文，中文用于理解和排练。

---

## 第 01 页 · 封面 · 开场 · 讲者：刘俊博

**【中】**

各位老师早上好，我是刘俊博。这是我们的期末项目：一台会自己浇水的智能花房。

先说一件事。这个项目大量用了 AI。但今天每个数字都是我们自己测的。AI 写，人测，人定。

今天讲三件事：它怎么工作，它在哪儿坏过，我们怎么知道它修好了。

**【EN】**

Good morning. I'm Liu Junbo. This is our final project: a smart greenhouse that waters itself.

One thing first. We used AI heavily. But every number you'll see today was measured by us. AI writes; humans measure and decide.

Three things today: how it works, where it broke, and how we know it's fixed.

---

## 第 02 页 · 团队 · 四个角色 · 讲者：刘俊博

**【中】**

四个人，四个角色，一个仓库。一条规矩：任何改动，评审通过才能合入。56 个 PR，没有例外。

**【EN】**

Four people, four roles, one repo. One rule: nothing merges without review. 56 PRs, no exceptions.

---

## 第 03 页 · 目录 · 三幕 · 讲者：刘俊博

**【中】**

三幕。它能跑。它坏过。它被证明了。先看机器。

**【EN】**

Three acts. It works. It broke. It's proven. Let's look at the machine.

---

## 第 04 页 · 我们造了什么 · 讲者：刘俊博

**【中】**

这是整机。四层：感知、决策、执行、上报。上报层有 OLED、小程序，还有局域网兜底，WiFi 挂了也不失明。

**【EN】**

Here it is. Four layers: sense, decide, act, report. Reporting has OLED, a mini-program, and a LAN fallback that works without WiFi.

---

## 第 05 页 · 五态状态机 · 讲者：刘俊博

**【中】**

五个状态。土壤低于 15% 浇 2 秒，等 30 秒复测，最多六轮。为什么拆五个？因为"再浇一次"和"为安全停下"不能共用一个分支。

**【EN】**

Five states. Below 15 percent, water two seconds, wait thirty, up to six rounds. Why five? Because "water again" and "stop for safety" must never share one branch.

---

## 第 06 页 · 硬件与成本 · 讲者：刘俊博

**【中】**

自购约 45 块。贵的不是钱，是调试，光标定就返工两次。

**【EN】**

Self-bought: about 45 yuan. The expensive part was never money; it was debugging. Calibration alone took two rounds.

---

## 第 07 页 · 标定 · 决定一切的线 · 讲者：刘俊博

**【中】**

标定，是台架上能跑和花盆里能跑的分界线。

第一次，干用空气，湿用湿巾裹着，2372 和 1050。都是错的。空气比任何土都干，真干透的土只读到 40%，高于阈值。系统看着正常，但永远不浇。植物悄悄渴死。

修正，干用烘干的土 1855，湿用完全浸没 857。

一个读到 40% 的静默失效，和一个健康系统，看起来一模一样。唯一的防御，是测真实的东西。

**【EN】**

Calibration is the line between "runs on the bench" and "runs in the pot."

The first time we did dry in air and wet in a damp wipe, 2372 and 1050. Both were wrong. Air is drier than any soil, so a truly dry pot only reads about 40 percent, well above the threshold. The system looks healthy, but it never waters. The plant quietly dies.

The fix was dry in oven-dried soil, 1855, and wet fully submerged, 857.

A silent failure reading 40 percent looks exactly like a healthy system. The only defense is testing the real thing.

---

## 第 08 页 · Bug 一 · 连浇计数器 · 讲者：刘俊博

**【中】**

第二幕。需求书有一条安全上限：连浇不超过六轮，六轮还干就停 10 分钟。从第一天就在代码里，一次没触发过。

为什么？浇水时计数器置一。复测还干，再浇，但那个分支忘了给计数器加一。计数器永远是一，永远到不了冷却。穿着安全功能外衣的死代码。

喂一个永远报干的传感器做模拟：修复前 20 次浇水、0 次冷却。修复后加了一行，六次浇水，然后冷却。

**【EN】**

Act two. The spec says: no more than six rounds of watering, then stop ten minutes. That logic was in the code from day one. It never fired once.

Why? Water once, counter goes to one. Recheck dry, water again, but that branch forgot to increment. Counter stays at one. Cooldown unreachable. Dead code in a safety feature's clothes.

We simulated it with a sensor that always says dry: before, 20 waterings, zero cooldowns. After one line added: six waterings, then cooldown.

---

## 第 09 页 · Bug 二 · 33 秒盲窗 · 讲者：刘俊博

**【中】**

第二个 bug。水位低，浇水必须停。但守护只写在浇水状态里。浇 2 秒有守护，30 秒复测没有。33 秒盲窗。

第一次修复帮了倒忙：给复测加继电器门控，可复测时继电器本来就断开，条件恒假。正解是把守护搬到分发器之上，所有活动状态共用一道门。

两个 bug 同一个规律：写在一个状态里的守护，只保护那一个状态。

它有 bug，也真失效过。能不能跑得比一次演示更久？周明希讲数据。

**【EN】**

Second bug. Low water must stop watering. But that check only lived in the watering state. Two seconds of watering, guarded. Thirty seconds of recheck, not guarded. A 33-second blind spot.

The first fix made it worse: a relay check on recheck, but the relay is already off during recheck, so always false. The real fix: move the check above the dispatcher, one gate for every active state.

Same lesson: a check written inside one state protects only that state.

It had bugs, and it did fail once. Can it run longer than a demo? Zhou Mingxi has the data.

---

## 第 22 页 · 现场演示（最后） · 讲者：鲁沛涵（刘俊博上台操作手机，不说词）

> **这页你说的话：无。** 自动浇水段（约 1 分钟）你坐着不动。听到鲁沛涵说 "Now the manual one"，举手机上台 → 点【浇水】 → 泵响后屏幕朝评委停两秒 → 回座。

**【中】**

【走位】自动浇水段：鲁沛涵一人在机器旁解说，刘俊博坐座位上不动。手机环节：鲁沛涵说"Now the manual one"时，刘俊博举手机上台，点浇水，泵响后把屏幕朝评委停两秒，然后回座。全程刘俊博不开口。

真机器，真植物。这盆土晾了两天，读数应该低于 15%。

（鲁沛涵指 OLED）土壤【念数字】，低于十五，待命。下一次采样切浇水态。（继电器响）继电器吸合，泵 2 秒，约 64 毫升。然后等 30 秒，让水渗进土里。测早了读数会骗人。OLED 爬过十五，回待命。

如果湿度高于 15%，它不浇。它拒绝。这是正确的决定，和它保护植物不被淹死是同一个判断。

自动的演示完了，现在看手动的。（刘俊博举手机上台，屏幕朝评委）

这是小程序，连的是巴法云。flower001 在线，实时数据，和 OLED 上是同一个数、同一个来源。他点浇水。（刘俊博点【浇水】，泵响）

刚才不是土壤触发的，是他在手机上按的。指令经巴法云 MQTT 下发。同一台泵，两条路：土壤说了算的自动，人说了算的手动。

---
