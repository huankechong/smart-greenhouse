# 周明希 · 中英对照讲稿

## 我讲的 PPT 页码：**10–13**（共 4 页，约 110 秒 ≈ 1.8 分钟）

| PPT 页码 | 这一页讲什么 | 时长 |
|---|---|---|
| **第 10 页** | 教训 | ~15 秒 |
| **第 11 页** | 68 小时长跑 | ~30 秒 |
| **第 12 页** | 如实的失败 | ~20 秒 |
| **第 13 页** | 手机控制 + 网页兜底 | ~45 秒 |

时钟：3:30–5:15 ｜ 上台说英文，中文用于理解和排练。

---

## 第 10 页 · 教训 · 讲者：周明希

**【中】**

谢谢俊博。这两个 bug 给了我们一个教训：写了保护代码还不够，我们必须测试它是否真正有效。

接下来，我会介绍长时间运行的数据，以及用户访问系统的方式。

**【EN】**

Thank you, Liu Junbo. These two bugs taught us one lesson: writing safety code is not enough. We must test whether it actually works.

Now, I’ll show our long-run data and the ways users can access the system.

---

## 第 11 页 · 68 小时长跑 · 讲者：周明希

**【中】**

我们的目标是运行 48 小时，测试累计达到了 68 小时。我们每 10 秒保存一条数据，在本地留下了超过两万四千条记录。

没有发生软件崩溃。三次重启都是因为更换充电宝。所以 68 小时是累计时长，不是连续运行。最长的一次连续运行是 53.12 小时。

但是，运行时间长，并不意味着每个传感器都一直正常。请看绿线上的这个点

**【EN】**

Our target was 48 hours. The test reached 68 hours in total. We saved one record every ten seconds, giving us over 24,000 local records.

There were no software crashes. The three restarts were caused by changing power banks. So 68 hours is cumulative, not continuous. The longest single run was 53.12 hours.

But running for a long time does not mean every sensor worked correctly. Now look at this point on the green line.

---

## 第 12 页 · 如实的失败 · 讲者：周明希

**【中】**

运行 14.93 小时后，土壤读数不再变化。我们更换了探头，但问题仍然存在。

接着，我们绕过面包板，将探头直接接到 ESP32，读数恢复了正常。根因是面包板供电轨接触不良，不是探头损坏。

**【EN】**

After 14.93 hours, the soil reading stopped changing. We changed the probe, but the problem remained.

Then we connected it directly to the ESP32, without the breadboard. The reading returned to normal. The cause was a bad power rail connection on the breadboard, not a faulty probe.

---

## 第 13 页 · 手机控制 + 网页兜底 · 讲者：周明希

**【中】**

最后，用户怎样查看和控制这台机器？一共有三种方式。

第一，我开发了微信小程序。它显示土壤湿度，并通过巴法云 MQTT 发送浇水指令。每次指令启动两秒的浇水。

第二，我加入了本地网页。手机连上机器自己的热点时，不需要外网，也能查看土壤湿度和光照。

第三，OLED 屏幕不需要网络就能显示数据。所以，即使云服务不可用，用户仍然可以查看机器的状态。

我的部分到这里。接下来，沛涵会介绍 3D 打印件。现场浇水演示放在最后。

**【EN】**

Finally, how can users check and control the machine? There are three ways.

First, I built a WeChat mini-program. It shows soil moisture and sends watering commands through Bemfa MQTT. Each command starts a two-second watering cycle.

Second, I added a local web page. When the phone joins the machine's own hotspot, users can check soil moisture and light without internet access.

Third, the OLED screen shows data without a network. So, even when the cloud is unavailable, users can still check the machine.

That is my part. Next, Peihan will present the 3D-printed parts. The live watering demo comes at the end.

---
