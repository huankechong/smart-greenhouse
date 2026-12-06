# ZHOU 个人讲稿 · Zhou Mingxi（周明希）

**负责页**：10–13（4 slides: lesson / 68h / failure / cloud & fallback）｜ **目标时长**：~5 min ｜ 全程英文

> 交接句已含在你的第一段与最后一段。上台前完整计时读一遍。

---

# Slide 10
Both of these bugs shipped with the comment "protection" on them. Neither had ever run.

So here is the sentence this project taught us, and the one I'd want you to remember: a safety feature that never runs is not a feature. It is a comment, wearing the costume of code.

The way you find those is not by hoping they trigger. It's by auditing every path, and simulating the states where they should.

---

---

# Slide 11
Hello, I'm Zhou Mingxi — I owned the cloud and data side. Junbo just showed you two bugs. The obvious next question: does it survive longer than a demo?

We designed a 48-hour test. We got 68 hours — from Wednesday night to Saturday evening, across three reboots, writing a record every ten seconds — 24,533 records to local flash. No cloud dependency. Zero panics. The three reboots were manual power cuts, not crashes.

I want to be precise about the wording, because it matters: this is cumulative run time across reboots — the longest single continuous segment is 53 hours. The CSV proves it, so we say it the way the CSV can prove.

On this chart: gold is light, green is air temperature, ochre is soil moisture. The green band on the left is where soil data is valid.

---

---

# Slide 12
And here is the honest part of that chart. After 14.93 hours, the soil channel died. One flat line, pinned at the range endpoint, for the remaining fifty-three hours.

The cause was not the sensor and not the firmware. It was a breadboard ground-rail contact failure — a physical connection gave up. Every other channel ran clean for the full 68 hours.

Why show our own failure? Three reasons. One: the log caught it — a measurement pipeline that notices when a channel dies is exactly what it's for. Two: the firmware kept running safely through the dead channel — it degraded, it didn't crash. Three: the post-mortem found the root cause in minutes, because the data was local and complete. Failures you can explain are worth more than successes you can't.

---


## 13 · App control & web fallback (60 s)

The machine is covered. Now, how do you reach it? Three ways. One, the WeChat mini-program, through Bemfa's MQTT service — this is our screen: flower001 online, moisture 63 percent, tap water, the command goes over MQTT, done in two seconds. Two, the LAN fallback page, built into the ESP32 itself. Phone joins the hotspot, open the browser, read soil moisture and light directly — no cloud, no internet, no dependency. Three, the OLED on the machine itself, zero network.

Why keep a fallback? Cloud platforms go down, routers reboot. Betting "can I see the data" on anyone's cloud hands the machine's eyes to someone else. The worse the network, the dumber the entry — but there is always at least one.

That's my part — Lu Peihan takes the physical body and the live demo.
