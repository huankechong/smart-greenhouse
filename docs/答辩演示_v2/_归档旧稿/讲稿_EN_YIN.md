# YIN 个人讲稿 · Yin Tianwu（殷天武）

**负责页**：17–23（7 slides: GitHub / PR24 / AI / numbers / limits / next / thanks）｜ **目标时长**：~3 min ｜ 全程英文

> 交接句已含在你的第一段与最后一段。上台前完整计时读一遍。

---

# Slide 17
Thank you, Lu. I'm Yin Tianwu — documentation and media. Now the last act: how four people actually built this together. Fifty-six pull requests, zero direct pushes to main. Branch names carry the author's role — r2-cloud, r4-report — so anyone can see who owned what. Members submit their own PRs; the lead reviews and merges. And the branch ruleset enforces an approving review on every merge — including the lead's own.

---

---

# Slide 18
One review, end to end. R4 — that's me — submitted the experiment report. The review found four template violations: the self-assessment form didn't match the official template, section dividers were missing, the cover roster was missing. I fixed everything on the same branch, and only then did it merge. The report you saw today is the fixed version of that conversation. The whole exchange is public on GitHub.

---

---

# Slide 19
And full disclosure, because you'd ask anyway: we used AI heavily. AI drafted firmware, scripts, and documents — forty-two of the fifty-six PRs ran through the lead's account with AI assistance. But every calibration number, every threshold, every merge was human — and the two bugs in act two were caught by human-run audits, not by AI. AI wrote; humans measured, decided, and merged. That discipline is why the numbers on the next sheet survive inspection.

---

---

# Slide 20
If you remember one slide, make it this one. Soil calibration 1855 and 857, from real dry potting mix and full submersion. Thresholds: fifteen percent, two seconds, thirty seconds, six rounds, ten minutes — each measured, then frozen. Pump flow 32.1 milliliters per second from a graduated cylinder. 68 hours cumulative, three reboots, longest segment 53.12 hours. 24,533 records at ten-second sampling. Soil valid 14.93 hours. Self-bought cost about 45 yuan inside a 150 budget. 56 pull requests, four users.

Every number has a method behind it. That's the whole project in one sheet.

---

---

# Slide 21
Three things we know are wrong, and exactly why. One: the light channel is blind at night — the divider saturates, 75.7 percent of night samples pinned near full scale. Fix identified: a BH1750 digital sensor. Two: soil readings drift with temperature, and we have no compensation — we document it, we don't average it away. Three: prototype wiring — prototype wiring — a class of contact failure we hit once. A soldered board removes that class of failure.

---

---

# Slide 22
Each limitation has a fix with a part number. BH1750 light sensor — about ten yuan, one afternoon. Temperature compensation — firmware-only, we already log temperature every ten seconds. Soldered rails plus OTA updates — about twenty yuan, and fixes stop needing a USB cable. Priorities chosen by what would fail first in a real home.

---

---

# Slide 23
Thank you. The plant is still alive — and the repo has the receipts. Questions welcome: numbers first, opinions second.
