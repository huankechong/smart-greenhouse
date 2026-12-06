# LIU 个人讲稿 · Liu Junbo（刘俊博）

**负责页**：01、02、03、04、05、06、07、08、09 ｜ **目标时长**：10:05 ｜ 全程英文

> 交接句已含在你的第一段与最后一段。上台前完整计时读一遍。

---

# Slide 1
Good morning, everyone. I'm Liu Junbo, and this is our final project: a smart greenhouse that waters itself — and the four people who built it on GitHub.

Four numbers to set the stage. Our soil sensor is calibrated between 1855 and 857 — raw ADC counts for bone-dry and fully-wet. Our pump delivers 32.1 milliliters per second, measured with a graduated cylinder, three runs. The machine has run for a cumulative 68 hours — that is not marketing, that is a CSV file with 24,533 rows. And we built all of this through 56 pull requests on GitHub, four contributors, nothing merged without review.

Today I'll show you how it works, where it broke, and how we know it's fixed.

---

---

# Slide 2
Quick word on the team, because this course is called Project Work. Four of us, four roles. Zhou Mingxi owned cloud and data — MQTT and the mini-program. Lu Peihan kept the print log for every 3D part. Yin Tianwu owned documentation and media — his report went through three review rounds. And I owned the firmware, the calibration, and the wiring.

One rule for all four of us: nothing merges without review. You'll see why that mattered.

---

---

# Slide 3
Three acts. Act one, it works — the machine, the hardware, and the calibration line that decides everything. Act two, it broke — two real bugs hiding inside our safety code, and how we caught them before they cost us a tank of water. Then act three, it's proven — 68 hours of data including one honest failure, and the GitHub story: 56 pull requests, four contributors, and where AI fits in.

Let's start with the machine.

---

---

# Slide 4
This is the assembled unit, on a lab desk in November. Four layers. Sense: a capacitive soil probe, a light sensor, and an air temperature-humidity sensor. Decide: a five-state program on the ESP32 — the brain, and where both bugs were hiding. Act: a relay driving a pump — two seconds per round, about 64 milliliters, guarded by a water-level float switch. Report: an OLED on the device, MQTT to the cloud, a WeChat mini-program, and a local web page, so if WiFi dies the machine doesn't go blind.

Everything you'll see today is in that loop: sense, decide, act, report.

---

---

# Slide 5
Here is the brain. Five states. Monitor: read sensors every second, report, touch nothing. Watering: soil drops below fifteen percent, relay clicks, pump runs two seconds. Recheck: we wait thirty seconds — water needs time to soak in, and a reading taken too early lies to you. Still dry? Another round, maximum six. Manual: a button in the mini-program, also two seconds. Cooldown: if six rounds don't fix the dryness, we suspect the sensor, not the plant — and we stop for ten minutes.

Why five states and not one big loop? Because "water again" and "stop for safety" must never share a branch. If they do, a bug in one hides inside the other. Act two is the story of exactly that.

---

---

# Slide 6
The bill of materials. The ESP32 board — fourteen yuan. Pump and tubing, about twenty-five. Tank, pot, soil — ten to twenty. Wiring, connectors — forty to sixty. Sensors, relay, OLED, and the 3D printing came from the lab kit, so for us those are free.

Let me read the bill. ESP32 board, 14.17 yuan. Pump and tube, 13.5. Tank 2.55, pot 3.89, soil 3.54. WAGO connectors and pigtails, 7.18. Sensors, relay, OLED, jumpers, breadboard, printing — all from the lab. Total self-bought: about 45 yuan, inside a 150-yuan budget. The expensive part was never money — it was print time and debugging time.

---

---

# Slide 7
This page is the most important one in act one, because calibration is the line between "works on a bench" and "works in a pot."

In November we calibrated the obvious way: "dry" meant holding it in air — 2372. "Wet" meant dipping it in a cup of water — 1050. Both numbers looked reasonable. Both were wrong. Air is drier than any soil can ever be, so real dry soil — a pot that hasn't been watered for a week — read around forty percent, safely above our threshold. The system looked healthy. It would never have watered anything. And that failure is silent: nothing crashes, no error appears. The plant just quietly dies.

We caught it the night before a 48-hour test. The fix: redefine dry as the probe buried in genuinely oven-dry potting mix — median 1855 — and wet as fully submerged — median 857. Now the endpoints match the physical world the sensor actually lives in.

The lesson is bigger than this sensor: a silent failure that reads forty percent looks exactly like a healthy one. The only defense is measuring the real thing, not a convenient stand-in.

---

---

# Slide 8
Now act two — the bugs. This one is my favorite, because it's embarrassing in a useful way.

Our spec had a safety limit: never water more than six rounds in a row — if the sensor keeps saying "dry" after six rounds, something is wrong with the sensor, so stop and cool down for ten minutes. That logic was in the code from day one. And in three weeks of running, it had never fired once.

Here's why. When the plant is dry, we water, and the counter is set to one. Then we wait thirty seconds and re-check. Still dry? Water again — but that branch forgot to increment the counter. So the counter stayed at one, forever. And the guard — "is one greater than or equal to six?" — is always false. The cooldown state was unreachable. It was dead code wearing the costume of a safety feature.

We found it the way we found most things: a line-by-line state audit, not by watching it fail. We wrote a simulation of the state machine, fed it a sensor that always says "dry". Before the fix: twenty re-checks, twenty waterings, zero cooldowns — a one-liter tank drains in about three and a half hours while your pot soaks. After the fix — which was one added line — six waterings, then cooldown, every single run.

---

---

# Slide 9
Bug two. We have a float switch in the tank: if water runs low, watering must stop. That guard protected the watering state perfectly.

But look at the timeline of one cycle. Water for two seconds — guard on. Then thirty seconds of recheck — guarded by nobody. Then, if it's still dry, another round. If the tank ran dry in that window, the pump would keep asking for water it couldn't get, and nothing would stop it. A thirty-three-second blind window.

Our first fix actually made it worse. We gated the recheck on "is the relay on?" — but during recheck the relay is off by definition, so that condition was never true, and the branch became dead code. The real fix in v1.5.1: move the guard above the state dispatcher, so it runs in every active state. One structural change, and the blind window closed.

Notice the pattern across both bugs: a guard inside one state protects one state. Safety logic belongs above the dispatcher.

---
