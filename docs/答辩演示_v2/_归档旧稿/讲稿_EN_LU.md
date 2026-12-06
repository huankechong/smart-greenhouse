# LU 个人讲稿 · Lu Peihan（鲁沛涵）

**负责页**：14–16（3 slides: 3D / why build / live demo）｜ **目标时长**：~3:30 ｜ 全程英文

> 交接句已含在你的第一段与最后一段。上台前完整计时读一遍。

---

# Slide 14
Hello — I'm Lu Peihan, I kept the print log. The physical body is ten parametric 3D-printed parts. Every part comes from a Python script — change a dimension, re-run, new part with its own geometry checks.

The story here: the water tank's listing page said the top diameter was 136 millimeters. Our calipers said 124 — the listing included a handle flange. A lid printed from the listing would have fallen straight through. So: measure the real object, then print. All ten parts printed; the chassis joints fit on the first try.

---

---

# Slide 15
You can buy a watering timer for sixty yuan. It waters by clock, not by soil — it can't tell a dry pot from a soaked one. It has no log, no history: when the plant dies, you can't ask why. Ours refuses when it shouldn't water, logs everything, and can be repaired for the price of a 14-yuan board. A machine you can interrogate beats a black box at any price.

Now — the part you've been waiting for. Junbo, the plant, please.

---

---

# Slide 16
This is the real machine and the real plant — this pot has been drying for two days. The OLED should read below fifteen percent.

(Lu operates; Junbo narrates if needed) Soil reads [number] — below fifteen. State: monitor. On the next sample it clicks into watering… relay on, pump runs two seconds — about 64 milliliters. Now it waits thirty seconds for the water to soak in — this wait is not wasted time, it's the difference between a real reading and a lying one. Second round. And the OLED is climbing — past fifteen — back to monitor. The plant asked for water, got exactly two seconds' worth, and the machine went back to sleep.

That covers automatic watering. Now the manual half — (holds up the phone, screen to the panel) this is the mini-program, connected to Bemfa. flower001 is online, and this area is the live data: the soil moisture here is the same number from the same source as the OLED — just carried to the phone. Temperature too, refreshing every ten seconds. Wherever the machine sits, its data reaches this screen. Data seen — now control. I tap WATER. (taps, pump fires) That wasn't triggered by dry soil — I pressed it on the phone, the command went over Bemfa's MQTT, same two seconds. One pump, two roads: the soil decides the automatic, I decide the manual.

If it doesn't water: the pot is above fifteen percent, and the machine has refused to water it — which is the correct decision. That refusal is the same judgment that protects real plants from drowning. We also have a recorded backup.

Now Yin Tianwu will close with the collaboration story.

---
