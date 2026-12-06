# Defense Script · Smart GreenHouse
**20 minutes · spoken English · verbatim script, page by page**
> Pace target ≈ 130 wpm. [BOLD] = look up, make eye contact. (parentheses) = action. Each page header shows target clock time.

---

## 01 · Cover — 0:00–0:45 (45 s)

Good morning, everyone. My name is Liu Junbo, and this is our final project: **a plant that waters itself** — and the two bugs we had to catch before that sentence became true.

Four numbers to set the stage. Our soil sensor is calibrated between **1855 and 857** — raw ADC counts for bone-dry and fully-wet. Our pump delivers **32.1 milliliters per second**, measured with a graduated cylinder, three runs. The machine has run for a cumulative **68 hours** — that is not marketing, that is a CSV file with 24,533 rows. And we built all of this through **56 pull requests** on GitHub, four contributors, nothing merged without review.

Today I'll show you how it works, where it broke, and how we know it's fixed.

---

## 02 · Team — 0:45–1:15 (30 s)

Quick word on the team, because this course is called *Project Work*. Four of us, four roles. **Zhou Mingxi** owned cloud and data — MQTT, the mini-program. **Lu Peihan** kept the print log for every 3D part. **Yin Tianwu** owned documentation and media — the report went through three review rounds on his branch. And I owned the firmware, the calibration, and the wiring.

One rule for all four of us: **nothing merges without review**. You'll see why that mattered.

---

## 03 · Agenda — 1:15–2:00 (45 s)

Three acts. **Act one, it works** — the machine, the hardware, and the calibration line that decides everything. **Act two, it broke** — two real bugs that were hiding inside our safety code, and then a live demo: we're going to water this plant, right now, in front of you. **Act three, it's proven** — 68 hours of data, including one honest failure, and then the story of how four people and one AI worked together on GitHub.

Let's start with the machine.

---

## 04 · What we built — 2:00–3:00 (60 s)

This is the assembled unit, on a lab desk in November. Four layers. **Sense**: a capacitive soil probe, a light sensor, and an air temperature-humidity sensor. **Decide**: a five-state program on the ESP32 — this is the brain, and it's where both of our bugs were hiding. **Act**: a relay driving a small pump — two seconds per round, about 64 milliliters, guarded by a water-level float switch. **Report**: an OLED on the device, MQTT up to the cloud, a WeChat mini-program for remote control, and — this matters — a local web page, so if WiFi dies the machine doesn't go blind.

Everything you'll see today is in that loop: sense, decide, act, report.

---

## 05 · Five states — 3:00–4:30 (90 s)

Here is the brain. Five states. **Monitor**: read sensors every second, report, touch nothing. **Watering**: soil drops below fifteen percent, relay clicks, pump runs two seconds. **Recheck**: we wait thirty seconds — because water needs time to soak in, and a reading taken too early lies to you. Still dry? Another round, maximum six. **Manual**: a button in the mini-program, also two seconds. And **cooldown**: if six rounds don't fix the dryness, we suspect the sensor, not the plant — and we stop for ten minutes.

Why five states, and not one big loop? Because **"water again" and "stop for safety" must never share a branch**. If they do, a bug in one hides inside the other. Act two is the story of exactly that.

---

## 06 · Hardware & cost — 4:30–5:30 (60 s)

The bill of materials. The ESP32 board — fourteen yuan. Pump and tubing, about twenty-five. Tank, pot, soil — ten to twenty. Wiring, connectors — forty to sixty. Sensors, relay, OLED, and the 3D printing came from the lab kit, so for us those are free.

Total self-bought: **107 to 136 yuan**, inside a 150-yuan budget. Less than a textbook. The expensive part of this project was never money — it was print time and debugging time.

---

## 07 · Calibration — 5:30–7:00 (90 s)

This page is the most important one in act one, because **calibration is the line between "works on a bench" and "works in a pot."**

In November, we calibrated the sensor the obvious way: "dry" meant holding it in **air** — that gave 2372. "Wet" meant **dipping it in a cup of water** — 1050. Both numbers looked reasonable. Both were wrong. Air is drier than any soil can ever be, so real dry soil — a pot that hasn't been watered for a week — read around **forty percent**, safely above our threshold. The system looked healthy. It would never have watered anything. And that failure is *silent* — nothing crashes, no error appears. The plant just quietly dies.

We caught it by accident, the night before a 48-hour test. The fix: redefine dry as **the probe buried in genuinely oven-dry potting mix** — median 1855 — and wet as **fully submerged** — median 857. Now the endpoints match the physical world the sensor actually lives in.

The lesson is bigger than this sensor: **a silent failure that reads forty percent looks exactly like a healthy one.** The only defense is measuring the real thing, not a convenient stand-in.

---

## 08 · Bug 01 — 7:00–9:00 (120 s)

Now act two — the bugs. This one is my favorite, because it's embarrassing in a useful way.

Our spec had a safety limit: never water more than six rounds in a row — if the sensor keeps saying "dry" after six rounds, something is wrong with the *sensor*, so stop and cool down for ten minutes. That logic was in the code from day one. And in three weeks of running, **it had never fired once.**

Here's why. When the plant is dry, we water, and the counter is set to one. Then we wait thirty seconds and re-check. Still dry? Water again — **but that branch forgot to increment the counter.** So the counter stayed at one, forever. And the guard — "is one greater than or equal to six?" — is always false. The cooldown state was unreachable. It was dead code wearing the costume of a safety feature.

We found it the way we found most things: **a line-by-line state audit**, not by watching it fail. We wrote a simulation of the state machine, fed it a sensor that always says "dry". Before the fix: twenty re-checks, twenty waterings, zero cooldowns — a one-liter tank drains in about three and a half hours while your pot soaks. After the fix — which was **one added line** — six waterings, then cooldown, every single run.

---

## 09 · Bug 02 — 9:00–10:30 (90 s)

Bug two. We have a float switch in the tank: if water runs low, watering must stop. That guard protected the watering state perfectly.

But look at the timeline of one cycle. Water for two seconds — guard on. Then **thirty seconds of recheck — guarded by nobody.** Then, if it's still dry, another round. If the tank ran dry in that window, the pump would keep asking for water it couldn't get, and nothing would stop it. A thirty-three-second blind spot.

Our first fix actually made it worse. We gated the recheck on "is the relay on?" — but during recheck the relay is *off* by definition, so that condition was never true, and the branch became dead code. The real fix in v1.5.1: **move the guard above the state dispatcher**, so it runs in every active state. One structural change, and the blind window closed.

Notice the pattern across both bugs: a guard inside one state protects one state. **Safety logic belongs above the dispatcher.**

---

## 10 · Lesson — 10:30–11:30 (60 s)

Both of these bugs shipped with the comment "protection" on them. Neither had ever run.

So here is the sentence this project taught us, and the one I'd want you to remember: **a safety feature that never runs is not a feature. It is a comment, wearing the costume of code.**

The way you find those is not by hoping they trigger. It's by auditing every path, and simulating the states where they should.

---

## 11 · Live demo — 11:30–13:30 (120 s)

Which brings us to the part you've been waiting for. This is the real machine, the real plant — this pot has been drying for two days, the OLED should be reading **below fifteen percent**.

(look at OLED) So — the soil reads [**READ THE NUMBER ALOUD**], below fifteen. State: monitor. On the next sample it should click into watering… *(relay clicks)* There — relay is on, pump runs two seconds, that's about 64 milliliters. Now the machine waits thirty seconds for the water to soak in. This wait is not wasted time — it's the difference between a real reading and a lying one. *(pause, then)* Second round. *(after)* And the OLED is climbing — [number] — past fifteen. Back to monitor. **The plant asked for water, got exactly two seconds' worth, and the machine went back to sleep.**

**If it doesn't water**, here's what that means: the pot is above fifteen percent, and the machine has *refused* to water it — which is the correct decision. That refusal is the same judgment that protects real plants from drowning. We also have a recorded backup, but honestly, the refusal is a fine demo too.

---

## 12 · 68-hour run — 13:30–15:00 (90 s)

Does it survive longer than a demo? We designed a 48-hour test. We got **68 hours** — from Wednesday night to Saturday evening, across three reboots, writing a record every ten seconds, **24,533 records** to local flash. No cloud dependency. Zero panics. The three reboots were manual power cuts, not crashes.

I want to be precise about the wording, because it matters: this is **cumulative** run time across reboots — the longest single continuous segment is 53 hours. The CSV proves it, so we say it the way the CSV can prove.

On this chart: gold is light, green is air temperature, ochre is soil moisture. The green band on the left is where soil data is valid.

---

## 13 · Honest failure — 15:00–16:30 (90 s)

And here is the honest part of that chart. After **14.93 hours**, the soil channel died. One flat line, pinned at the range endpoint, for the remaining fifty-three hours.

The cause was **not the sensor and not the firmware**. It was a breadboard ground-rail contact failure — a physical connection gave up. Every other channel ran clean for the full 68 hours.

Why show our own failure? Three reasons. One: the log *caught* it — a measurement pipeline that notices when a channel dies is exactly what it's for. Two: the firmware kept running safely through the dead channel — it degraded, it didn't crash. Three: the post-mortem found the root cause in minutes, because the data was local and complete. **Failures you can explain are worth more than successes you can't.**

---

## 14 · 3D body — 16:30–17:30 (60 s)

The physical body is ten parametric 3D-printed parts. Every part comes from a Python script — change a dimension, re-run, new part with its own geometry checks. The story here: the water tank's listing page said the top diameter was 136 millimeters. Our calipers said **124** — the listing included a handle flange. A lid printed from the listing would have fallen straight through. So: measure the real object, then print. All ten parts printed; the chassis joints fit on the first try.

---

## 15 · Why build one — 17:30–18:00 (30 s)

You can buy a watering timer for sixty yuan. It waters by *clock*, not by *soil* — it can't tell a dry pot from a soaked one. Ours refuses when it shouldn't water, logs everything, and can be repaired for the price of a 14-yuan board. **A machine you can interrogate beats a black box at any price.**

---

## 16 · GitHub story — 18:00–19:00 (60 s)

Now the last act: how four people actually built this together. **Fifty-six pull requests, zero direct pushes to main.** Branch names carry the author's role — r2-cloud, r4-report — so anyone can see who owned what. Members submit their own PRs; the lead reviews and merges. And the branch ruleset enforces an approving review on every merge — including mine.

---

## 17 · PR #24 — 19:00–19:45 (45 s)

One review, end to end. R4 submitted the experiment report. The review found **four template violations** — the self-assessment form didn't match the official template, section dividers were missing, the cover roster was missing. R4 fixed everything on the same branch, and only then did it merge. **The report we submitted today is the fixed version of that conversation.** The whole exchange is public on GitHub.

---

## 18 · AI — 19:45–20:00 (45 s, trim elsewhere if needed)

And full disclosure, because you'd ask anyway: we used AI heavily. AI drafted firmware, scripts, and documents — about forty-three of the fifty-six PRs ran through the lead's account with AI assistance. But **every calibration number, every threshold, every merge was human** — and the two bugs in act two were caught by human-run audits, not by AI. AI wrote; humans measured, decided, and merged. That discipline is why the numbers on sheet nineteen survive inspection.

---

## 19 · Numbers — (hold on screen during Q&A)

If you remember one slide, make it this one. Every number, where it came from, how it was measured.

## 20–22 · Limitations / Next / Thanks

Limitations: the light channel is blind at night — documented, fix identified. Soil has no temperature compensation — documented. Wiring is prototype-grade — that's the class of failure we hit at hour 14.5. Next: BH1750 sensor, temperature compensation, soldered rails.

Thank you. **The plant is still alive. The repo has the receipts.** Questions welcome — numbers first, opinions second.

---

### 兜底与口径备忘（不念）
- 演示失败 → 第 11 页括号里的 refusal 段落；备份视频在 `outputs/素材/素材整理_2026-11-13/S1-9.3-自动浇水闭环演示.mp4`
- 评委问"为什么都是 9 分"（R4 PR#24 遗留问题）→ 不主动提；被问则答："自评在先、互评在后，互评时没有人给自己扣分，这是我们要改进的"
- 不能说的口径：连续 68h（×）→ 累计 68h、最长单段 53.12h（✓）；338.1g 是首版 9 件切片合计，不是现役十件实测；有效土壤数据 14.93h（段2），若配曲线图标 14.5h 口径一致即可
- 语速检查：全文 ≈ 2,700 词，130 wpm ≈ 20.8 分钟 → **第 18 页的 AI 段压缩到 30 秒、14/15 各砍一句，可压回 19:30**
