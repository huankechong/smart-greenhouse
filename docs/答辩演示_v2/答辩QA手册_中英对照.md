# 答辩 Q&A 手册 · 中英对照（15 题）

> **用法**：不念。答辩前每人通读一遍，Q&A 时谁负责的领域谁答。每题先【中】后【EN】，英文是上台说的口语。
> **原则**：答案只用可溯源的事实（口径表 / AR 审计报告 / 固件源码）。拿不准就说"这个数据在仓库里，我可以会后查"，不要现场编。
> **答题节奏**：先一句结论，再一到两句依据，停。不展开，等评委追问。

---

## 第一部分 · 技术细节（评委最爱挖的）

### Q1. 阈值为什么是 15%？怎么定的？

**【中】** 实测定的。我们把土从干到湿分几档晾，记录每档的植物状态和探头读数。低于 15% 时叶片开始发蔫，高于 30% 长期泡着有烂根风险。15% 是"该浇了"的临界，多次试验后冻结为固件常量，不再改动。

**【EN】** We measured it. We let the soil dry in stages and recorded the plant's state and the probe reading at each stage. Below 15 percent the leaves start wilting. Above 30 percent for long periods risks root rot. 15 percent is the "water now" threshold. After several trials we froze it as a firmware constant.

> 可追问：不同植物阈值不一样怎么办？→ 答：阈值是常量，改一个数重编译即可；未来可做成小程序可配置。

---

### Q2. 68 小时里为什么重启了三次？

**【中】** 充电宝供电，电不够了就换一个，三次都是这个原因。所以 68 小时是跨重启的累计时长，最长单段连续是 53.12 小时。CSV 里有 4 条重启标记，我们如实报告，不说"连续 68 小时"。

**【EN】** It was running on a power bank, and we swapped it when one ran low. All three reboots were that. So 68 hours is cumulative across reboots. The longest single continuous run is 53.12 hours. The CSV has four reboot markers. We report it honestly, not as "68 hours continuous."

> 可追问：为什么不用插座？→ 答：实验室电源位置和机器摆放不在一起，充电宝更灵活，但也暴露了供电不稳的问题。

---

### Q3. 土壤通道失效，怎么确定不是传感器坏了？

**【中】** 逐层排除。先换备用探头，读数还是锁死，排除探头。再绕开面包板，把线直连到 ESP32，读数立刻恢复，锁定面包板。现在机器上插的就是当时那支探头，一直正常工作。

**【EN】** We ruled things out layer by layer. First we swapped in a spare probe; readings were still stuck, so the probe wasn't the cause. Then we bypassed the breadboard and wired straight to the ESP32; readings recovered instantly. That isolated the breadboard. The probe in the machine right now is that same one, still working.

> 可追问：为什么不早点发现？→ 答：日志抓住了它。读数锁死在量程端点，正常土壤不会这样，数据上一眼能看出。

---

### Q4. 连浇上限那个 bug 为什么三个星期没发现？

**【中】** 因为触发条件太苛刻：要连续六轮浇完土还是干的。真实植物很少走到那一步，浇一两轮就湿了。我们是主动做状态机模拟才发现的——喂一个永远报干的传感器，跑出 20 次复测、20 次浇水、0 次冷却。

**【EN】** Because the trigger is rare: six rounds of watering and the soil still dry. Real plants rarely get there; one or two rounds usually wets the soil. We found it by simulating the state machine with a sensor that always reports dry. That produced 20 rechecks, 20 waterings, zero cooldowns.

> 可追问：这说明什么？→ 答：安全功能不能靠"等它触发"来验证，必须主动模拟每条路径。

---

### Q5. 33 秒盲窗那个 bug，第一次修复为什么反而更糟？

**【中】** 第一次我们给复测状态加了一个"继电器是否吸合"的门控，想用它在复测时也能停泵。但复测时继电器本来就是断开的，这个条件永远为假，等于又加了一段死代码。正解是把水位守护搬到状态分发器之上，所有活动状态共用一道门。

**【EN】** The first fix added a "is the relay on" gate to the recheck state, hoping it could stop the pump during recheck too. But the relay is already off during recheck, so the condition was always false. We just added another piece of dead code. The real fix was moving the water-level guard above the state dispatcher, so every active state shares one gate.

> 可追问：怎么验证修好了？→ 答：四场景状态机模拟，包括"复测途中水位跌落"这个场景，AR10 报告有记录。

---

### Q6. 水泵流量 32.1 ml/s 怎么测的？

**【中】** 量筒接水，秒表计时，11 月 10 日实测，测了三轮。每轮浇水 2 秒约 64 毫升，六轮约 384 毫升，一升水箱够浇两个多完整周期。

**【EN】** Graduated cylinder and stopwatch, measured on November 10th, three runs. A two-second round is about 64 milliliters; six rounds is about 384, and the one-liter tank covers more than two full cycles.

> 可追问：水泵老化流量变了怎么办？→ 答：这是已知局限，目前没有流量自检。可以加一个水箱称重或流量计，已列入改进方向。

---

### Q7. 为什么用巴法云？它倒闭了怎么办？

**【中】** 巴法云是免费的 MQTT 服务器，接微信小程序方便，课程周期内够用。它要是停了，机器不受影响——自动浇水完全在本地运行，不依赖任何云。云只是远程看的入口之一，另外还有局域网兜底页和机上 OLED，两个都不需要外网。

**【EN】** Bemfa is a free MQTT server that connects easily to the WeChat mini-program, and it was enough for a one-semester course. If it shuts down, the machine doesn't care. Automatic watering runs entirely locally. The cloud is just one way to look at it remotely; the LAN page and the OLED are two more that need no internet at all.

> 可追问：局域网页怎么访问？→ 答：机器连的是实验室 CPE，手机连同一个网，浏览器开机器的 IP。页面带访问令牌，没令牌返回 401。具体 IP 开机时串口打印，CPE 分配的。

> 可追问：数据存在哪？→ 答：本地每 10 秒落一条 CSV，68 小时 24,533 条全在本地，云端只是转发。

---

### Q8. 为什么用面包板，不直接用 PCB？

**【中】** 课程周期里面包板是原型阶段最快的方式，改接线几分钟。代价是接触可靠性不如 PCB，土壤通道那次失效就是这个原因。这是我们在报告里如实列出的局限，下一步换焊接洞洞板。

**【EN】** For a one-semester project, a breadboard is the fastest way to prototype; rewiring takes minutes. The cost is contact reliability. The soil channel failure came from exactly that. We list it as a known limitation in the report, and the next step is a soldered board.

> 可追问：如果重做一次？→ 答：一开始就用焊接轨，那次失效就不会发生。

---

### Q9. 光通道夜间失明是怎么回事？

**【中】** 光敏电阻配分压电路，夜里暗态时输出饱和。68 小时数据里，75.7% 的夜间采样读数达到或接近满量程，其中 71.4% 顶满 4095。白天有效，夜里分不清"全黑"和"微光"。修复方案已定：换 BH1750 数字照度传感器，约 10 块钱，I2C 地址 0x23，不和 OLED 冲突。

**【EN】** The photoresistor with a voltage divider saturates in the dark. In the 68-hour data, 75.7 percent of night samples reached or approached full scale, and 71.4 percent hit the 4095 ceiling. It works in daylight but can't tell "pitch black" from "dim light" at night. The fix is identified: a BH1750 digital light sensor, about ten yuan, I2C address 0x23, no conflict with the OLED.

> 可追问：这个影响浇水决策吗？→ 答：不影响。光照目前只用于记录，不进浇水判断。

---

### Q10. 传感器读数随温度漂移，怎么处理？

**【中】** 电容式土壤传感器的读数会随温度漂移，我们目前没有补偿。DHT11 测的是空气温度，不是土温。热天下午漂 5% 是合理推测，但我们没有实测数据，所以报告里写的是"已记录、未补偿"，不把它平均掉。

**【EN】** Capacitive soil sensors drift with temperature, and we have no compensation yet. The DHT11 measures air temperature, not soil temperature. A 5 percent drift on a hot afternoon is a reasonable estimate, but we have no measured data, so the report says "documented, not compensated." We don't average it away.

> 可追问：这会影响 15% 阈值判断吗？→ 答：会，这是真实局限。下一步加土温传感器做补偿，修正表可以用已有的 68 小时数据建。

---

## 第二部分 · 项目管理与协作

### Q11. 四个人贡献怎么分的？56 个 PR 谁做的？

**【中】** 56 个 PR 按账号分：负责人 42 个，文档 8 个，上云 5 个，打印 1 个。但 PR 数不等于工作量——打印那 1 个 PR 是 11 个实体件的完整日志，文档那 8 个是三轮评审改出来的。分支名带作者角色，r2-cloud、r4-report，谁做了什么一目了然。

**【EN】** 56 PRs by account: 42 from the lead, 8 on documentation, 5 on cloud, 1 on printing. But PR count isn't workload. That one printing PR holds the full log for 11 physical parts; the 8 documentation PRs came out of three review rounds. Branch names carry the author's role, r2-cloud, r4-report, so anyone can see who owned what.

> 可追问：一个人 42 个 PR 是不是他做了大部分？→ 答：固件和 3D 脚本确实是负责人主力，但每个标定值、每次演示都是四人一起做的。

---

### Q12. AI 用了这么多，哪些是人做的？

**【中】** AI 写初稿：固件框架、参数化脚本、审计报告、文案。人决定的事：每个标定值（1855、857 是人测的）、每个阈值（15%、2 秒、6 轮）、做什么不做什么、每一次合并。第二幕那两个 bug 是人跑状态机模拟抓出来的，AI 没发现。同一套纪律也抓过 AI 的错。

**【EN】** AI drafted: the firmware skeleton, parametric scripts, audit reports, copy. Humans decided: every calibration value (1855 and 857 were measured by us), every threshold (15 percent, 2 seconds, 6 rounds), what to build and what to cut, every merge. The two bugs in act two were caught by human-run simulation, not by AI. The same discipline caught AI's mistakes too.

> 可追问：AI 出过什么错？→ 答：有。代码审计里抓过 AI 写的防除零漏洞和硬停机逻辑问题，AR16、AR17 报告有记录。

---

### Q13. 为什么一开始标定用空气和水，不直接用土？

**【中】** 当时觉得"最干"和"最湿"就是空气和水，是最直观的极限。没考虑到传感器实际工作在土里，土的介电常数范围比空气到水窄得多。结果整个映射区间被压缩，真干土只显示 40%。这是 11-12 版固件的教训，后来改成烘干土和完全浸没。

**【EN】** At the time, air and water seemed like the obvious extremes: driest and wettest. We didn't account for the sensor working in soil, whose dielectric range is much narrower than air-to-water. That compressed the whole mapping, so truly dry soil showed only 40 percent. That was the lesson of the November 12 firmware. We switched to oven-dried soil and full submersion.

> 可追问：这是谁发现的？→ 答：48 小时测试前一晚，负责人做预检时发现真干土读数不对。

---

### Q14. 如果重新做一次，会改什么？

**【中】** 三件事。第一，标定一开始就用真干土，不走空气和水的弯路。第二，面包板换焊接轨，土壤通道那次失效就不会发生。第三，加 OTA，修 bug 不用插 USB 线搬机器。优先级按"在真实家庭里什么会先坏"排，不按什么好玩排。

**【EN】** Three things. One, calibrate with real dry soil from the start, skip the air-and-water detour. Two, soldered rails instead of a breadboard; the soil channel failure wouldn't have happened. Three, OTA updates, so fixing a bug doesn't mean plugging in a USB cable and moving the machine. Priorities by what would fail first in a real home, not by what's fun.

> 可追问：那现在这套能直接家用吗？→ 答：能跑，但接线是原型级。家用前要换焊接板，这是下一步。

---

### Q15. 这个项目和市面上几十块的定时浇水器比，价值在哪？

**【中】** 定时器按时钟浇，不按土壤浇，分不清干花盆和泡水的花盆。我们这台按实测湿度浇，不该浇时会拒绝；68 小时数据全程能回放；坏了 14 块钱换块板子就能修。重点不是更便宜，是一台你能问它"为什么"的机器。为什么浇、为什么没浇，数据拿出来看。

**【EN】** A timer waters by the clock, not by the soil; it can't tell a dry pot from a waterlogged one. Ours waters by measured moisture and refuses when it shouldn't. Its 68 hours of data replay from start to end. If it breaks, a 14-yuan board fixes it. The point isn't cheaper. It's a machine you can ask "why." Why it watered, why it didn't. Pull up the data and look.

> 可追问：成本多少？→ 答：自购约 45 元，预算 150。传感器、继电器、OLED、打印都是实验室提供。

---

## 附 · 答不上来时的兜底话术

**【中】** "这个数据在仓库里有完整记录，我现在不确定具体数字，会后可以发给您。"

**【EN】** "That's documented in the repo. I'm not certain of the exact number right now, but I can send it to you after."

**不要**现场编数字。评委追问两轮就会露馅，而一句"我会后发给您"反而显得严谨。
