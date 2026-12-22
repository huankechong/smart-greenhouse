/*
 * ============================================================
 *  智能花房养护站 Smart GreenHouse — 主程序 v1.9
 *  《Introduction to Project Work》Final Project
 *  Liu Junbo · DT1班
 *  License: CC BY-NC 4.0 (https://creativecommons.org/licenses/by-nc/4.0/)
 *           可转载、改编（须署名），不得商用；详见仓库根目录 LICENSE
 * ============================================================
 *  设计思路：一套代码从 W1 用到答辩。文件头部的"功能开关"
 *  每周开启一个，改完重新编译上传即可，代码不用大动：
 *
 *    W1  传感器逐个点亮 → 全部开关保持 0，串口看数据
 *    W2  执行闭环       → 接好继电器+水泵后 EN_WATER=1
 *    W3  上云           → EN_WIFI/EN_MQTT/EN_WEB 改 1
 *
 *  上传提示（踩过的坑）：如果报 "not responding / not in sync"，
 *  按住板上 BOOT 键再点上传，出现 Connecting 后松开。
 *
 *  v1.1（2026-10-17 代码审计修复）：修复 0% 哨兵误判、WiFi 掉线不重连、
 *  手动浇水改非阻塞、凭据移入 config.h、魔法数字常量化、标定防呆自检。
 *  详见《AR01_GreenHouse代码审计修复报告_2026-10-17.md》
 *
 *  v1.5（2026-10-20 AR10 全量代码审计修复，详见 docs/审计报告/AR10）：
 *    ① [🔴高] 连浇上限计数 bug：状态2 复测后再浇时 waterRounds 未自增，恒为 1，
 *       MAX_ROUNDS_PER_CYCLE 上限永远触发不了 → 已修（再浇前 waterRounds++）
 *    ② [🟡中] 水位保护空窗：状态2 复测等待 30s / 状态3 手动浇水期间水位变低无人停泵
 *       → waterTick 顶部按 waterState∈{1,2,3} 统一断泵（v1.5.1 重构：原 relayIsOn()
 *       门控在状态2 是死代码——进入状态2 前继电器必已断，电平门恒假）
 *    ③ [🟡中] MQTT "ON"/"On" 大小写拒收 → 统一 toLowerCase 后比对
 *    ④ [🟢低] 标定防呆补两条：量程超 0..4095 报错、干湿差 <800 警告
 *  v1.4（2026-10-19 水位检测换浮球开关）：EN_LEVEL 从"读模拟量比阈值"改成
 *    "读干接点 + 消抖"。浮球开关是无源干接点（P52 / M10 / 常开 / 0~110V，
 *    43→52mm 修正：P43 报警点太高，1L 桶可用余量不足 650ml；P52 报警点 52mm，
 *    余量 700ml 够单轮浇灌上限），
 *    比电阻式雨滴板可靠：不电解、不受瓶壁影响、断线默认判"没水"（fail-safe）。
 *    删除 LEVEL_DRY_RAW；新增 LEVEL_WET_CLOSED 极性宏 + LEVEL_INTERVAL_MS 节流 +
 *    连续 3 次一致才认（水面波动会让干接点抖）。
 *  v1.3（2026-10-19 上电毛刺）：继电器"先锁电平再开输出"，避免低电平触发模块上电误吸合
 *  v1.2（2026-10-19 异常保护）：补两条"长期跑会出事"的缺口——
 *    ① 连浇上限：连续 MAX_ROUNDS_PER_CYCLE 轮仍判缺水 → 停水冷却 10 分钟并红灯快闪
 *       （防传感器脱土/线松导致每 33 秒一轮、无限浇下去）
 *    ② 低水位保护：EN_LEVEL=1 时读浮球开关（v1.4 改为干接点），水位低则拒绝启动、浇到一半也会停泵
 *       （防水箱空了泵空转干烧）
 *  两条都是"默认关闭"，接好传感器再开，不影响 W1/W2 的既有节奏。
 */

// ==================== 功能开关（按周开启） ====================
#define EN_DHT  1   // 三针版已插 a26–a28，D33→b27；驱动 DHTesp 1.19（AR42 换，见 readSensors 注释）
#define EN_OLED  1   // 2026-11-18 启用：屏已接（VCC/GND→下轨、SDA→D21、SCL→D22），U8g2 2.36.19 已装
#define EN_WATER  1   // 标定与水位保护都实测通过 → 全自动闭环（=1 会真实出水）
#define EN_WIFI  1   // 连 CPE 网络；云端曲线记录
#define EN_MQTT  1   // 10s 上行 + 远程浇水通道
#define EN_WEB  1   // 局域网保底页（无外网时仍可读传感器）
#define EN_LEVEL  1   // 浮球极性三测确认 LEVEL_WET_CLOSED=false

// ==================== 引脚定义（对照《花房接线规划表.md》） ====================
#define PIN_SOIL    34   // 土壤湿度 AO → ADC1（只读脚，不能接输出设备）
#define PIN_LIGHT   35   // 光敏 AO    → ADC1（只读脚）
#define PIN_DHT     33   // 温湿度 DATA（41号）
#define PIN_RELAY   26   // 继电器 IN（16号）
#define PIN_LED_R   25   // 双色LED 红（13号，课堂双色LED实验件复用为状态灯）
#define PIN_LED_G   27   // 双色LED 绿（13号）
#define PIN_LEVEL   32   // v1.4 浮球开关干接点（第 10 件替换盖中心孔穿出）→ 数字输入，1kΩ 上拉到 3V3

// ==================== 标定/浇水参数（2026-11-19 实测定稿） ====================
// 两个标定端点已完成三轮修订：DRY 用真干土、WET 用完全浸没。
// ⛔ 若更换土壤传感器，必须重新标定并先保持 EN_WATER=0；否则估偏会永远
//    不浇水或反复浇水。标定脚本可用 --write 回写下面两行。
const int SOIL_RAW_DRY = 1855;        // 烘干土实测 1849~1857 中值。⚠ 不能用空气悬空值(2372)：土永远到不了那么干，会让真干土显示 40% 而永不浇水
const int SOIL_RAW_WET = 857;         // 完全浸没实测 852~862 中值。⚠ 不能用"蘸水"值(1050)：浸没后读数更低，100% 才对应饱和
const int SOIL_THRESHOLD_PCT  = 15;   // 15%：8x8 盆的合理下限。太低（如 7%）土已严重缺水，对植物不好
const unsigned long WATER_MS  = 2000;    // 2s ≈64ml（泵实测 32.1ml/s），6 轮 ≈384ml，1L 桶够两个多周期
const unsigned long SETTLE_MS = 30000;   // 浇完等 30 秒复测（防反复触发）
const unsigned long MANUAL_WATER_MS = 2000; // 远程手动浇水，与自动同长 ≈64ml
const int RELAY_ACTIVE_HIGH = 1;  // 继电器触发极性：吸合=高电平填1；实测相反就改0

// ---------- v1.2 异常保护参数 ----------
const int           MAX_ROUNDS_PER_CYCLE = 6;        // 一次处理最多连浇 6 轮（6×WATER_MS，当前 6×2s≈12s≈384ml）
const unsigned long COOLDOWN_MS  = 600000;           // 触发上限后冷却 10 分钟再恢复自动

// ---------- v1.4 水位检测（浮球开关，干接点） ----------
const bool          LEVEL_WET_CLOSED = false;        // false = 没水时触点闭合（常闭型）。⚠ 接反了会"有水报低水位"。
                                                     //   实测链条：贴杆尖(没水)=闭合=LOW→判"低"；靠盖端(有水)=断开=HIGH→判"正常"
                                                     //   （11-12 的 true 判断被 11-18 实机三次观测推翻：当时把"浮子位置"读反了）
const unsigned long LEVEL_INTERVAL_MS = 100;         // 干接点采样周期（100ms 足够，远快于 3s 浇一轮）
const uint8_t       LEVEL_STABLE_N = 3;              // 连续 3 次一致才认（水面波动会抖，别只看 1 次）
const bool          LEVEL_USE_INTERNAL_PULLUP = false; // 外部 1kΩ 上拉时填 false（内部 45kΩ 太弱，
                                                       //   干簧管湿电流不够会在触点氧化后时通时断）

// ---------- 运行周期参数（v1.1 常量化，改节奏只动这里） ----------
const unsigned long SENSOR_INTERVAL_MS  = 5000;   // 传感器采样 + 串口打印周期
const unsigned long OLED_INTERVAL_MS    = 1000;   // OLED 刷新周期
const unsigned long PUBLISH_INTERVAL_MS = 10000;  // 云端上报周期
const unsigned long LOG_INTERVAL_MS     = 10000;  // [P21] 本地 CSV 记录周期（与上报解耦）
const unsigned long WIFI_TIMEOUT_MS     = 15000;  // 启动时连 WiFi 的超时
const unsigned long WIFI_RETRY_MS       = 30000;  // 运行中掉线自动重连间隔

// ==================== 巴法云配置（W3 只需填 WiFi 和 UID） ====================
#if EN_WIFI
#include <WiFi.h>
#include "config.h"               // WiFi/UID 凭据集中管理，分享前脱敏（见 config.h 头注释）
unsigned long lastWifiRetry = 0;  // WiFi 掉线重连计时（v1.1：支持运行中自动重连）
#endif
// ---------- v1.6 开关依赖守卫（编译期就报错，不给"隔 60 行才报错"的机会）----------
#if EN_MQTT && !EN_WIFI
#error "EN_MQTT 需要 EN_WIFI=1（MQTT 跑在 WiFi 之上）"
#endif
#if EN_WEB && !EN_WIFI
#error "EN_WEB 需要 EN_WIFI=1（WebServer 走网络）"
#endif

#if EN_MQTT
#include <PubSubClient.h>
#include "config.h"               // MQTT_UID 在 config.h（含 include guard，重复包含安全）
const char* MQTT_SERVER = "bemfa.com";
const int   MQTT_PORT   = 9501;
const char* TOPIC_DATA  = "cYQ9geudA004";  // 传感器主题(004)数据上行——真实主题名，已建好勿改
const char* TOPIC_CMD   = "4QT4BZIBM001";  // 插座主题(001)指令下行——真实主题名，已建好勿改
const unsigned long MQTT_RETRY_MS = 5000;  // MQTT 重连间隔
WiFiClient espClient;
PubSubClient mqtt(espClient);
unsigned long lastMqttRetry = 0;
#endif

// ==================== 传感器/OLED 对象 ====================
#if EN_DHT
#include <DHTesp.h>                             // [AR42] Adafruit DHT 1.4.7 在关中断区按循环次数计超时且
DHTesp dht;                                     //   超时不提前退出，core 3.x 下单次可关中断数百 ms → CPU1 IWDT panic
                                                //   （12-04 反复重启根因）。DHTesp 每边沿按 micros() 硬超时 90µs、
                                                //   超时立即退出临界区：最坏 83×90µs≈7.5ms，远低于 300ms 看门狗
#endif
#if EN_OLED
#include <Wire.h>
#include <U8g2lib.h>
// 显式指定 SCL/SDA 引脚：core 3.x 下 u8g2 内部 Wire.begin() 会重置引脚配置，
// 导致屏能 ACK 但显示数据发不出去（黑屏）。给构造器传引脚让 U8g2 自己管 I2C 初始化。
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, 22, 21);  // SCL=22, SDA=21
#endif
#include <LittleFS.h>    // [P9 修复] 移出 EN_WEB 条件块——本地记录独立于 Web 开关
#if EN_WEB
#include <WebServer.h>   // ESP32 核心自带，无需安装
WebServer server(80);
#endif

// ==================== 全局读数 ====================
int   gSoilRaw = 0, gSoilPct = 0;
int   gLightRaw = 0;
float gTemp = NAN, gHum = NAN;
bool  gSensorReady = false;     // 首次读数完成标志：0% 是合法湿度，不能拿 0 当"无数据"哨兵（v1.1 修复）
bool  gLevelLow = false;        // v1.2：水位过低标志（EN_LEVEL=1 时才更新）
bool  gLevelReady = false;      // v1.4：首次稳定判定完成前，保护逻辑按"未知"处理（不启动浇水）
int   waterState = 0;          // 0=监视 1=浇水中 2=停水复测中 3=远程手动浇水中 4=冷却保护中
int   waterRounds = 0;         // v1.2：本处理周期已连浇轮数，恢复湿度或冷却结束时清零
unsigned long waterTimer = 0;
unsigned long manualMs = 0;     // 状态3手动浇水的时长
unsigned long lastLevelWarn = 0; // v1.2：低水位日志节流（10 秒一条，防串口刷屏）
unsigned long tLevel = 0;        // v1.4：干接点采样计时
bool          levelLast = false; // v1.4：上一次原始采样
uint8_t       levelSame = 0;     // v1.4：连续一致次数

// ---------- 继电器极性封装（低电平触发的模块只需改 RELAY_ACTIVE_HIGH） ----------
void relayOn()  { digitalWrite(PIN_RELAY, RELAY_ACTIVE_HIGH ? HIGH : LOW); }
void relayOff() { digitalWrite(PIN_RELAY, RELAY_ACTIVE_HIGH ? LOW  : HIGH); }
// relayIsOn() 不参与保护逻辑（保护按 waterState 判定，不读继电器——复测期继电器已断，读它会恒假），只留排障用

// ---------- v1.6 安全映射：替代 Arduino map() 宏 ----------
// 为什么不用 map()：它是宏，内部做 (x-in_min)*(out_max-out_min)/(in_max-in_min)，
// 当 in_max == in_min 时【除零】→ ESP32 硬件异常 panic → 重启。
// 而"标定值填成相等/填反"是本项目最容易发生的误操作。必须在这里拦。
int safeMap(int x, int inMin, int inMax, int outMin, int outMax) {
  if (inMax == inMin) return outMin;              // 退化：不除零，直接给端点值
  long v = (long)(x - inMin) * (outMax - outMin) / (long)(inMax - inMin) + outMin;
  int lo = min(outMin, outMax), hi = max(outMin, outMax);
  return (int)constrain(v, (long)lo, (long)hi);
}

// ---------- 模拟口均值滤波：10 次取平均，抑制读数抖动（报告可写的技术点） ----------
int readAverage(int pin) {                      // [P29/P30] v1.9：中值滤波替代均值
  const uint8_t N = 9;                           // 实测尖峰都是单点错值，中值滤波对单点尖刺免疫
  int v[N];
  for (uint8_t i = 0; i < N; i++) { v[i] = analogRead(pin); delayMicroseconds(500); }
  for (uint8_t i = 1; i < N; i++) {              // 插入排序取中值（N=9 开销可忽略）
    int k = v[i]; int8_t j = i - 1;
    while (j >= 0 && v[j] > k) { v[j+1] = v[j]; j--; }
    v[j+1] = k;
  }
  return v[N/2];
}

void readSensors() {
  gSoilRaw  = readAverage(PIN_SOIL);
  // 电容式传感器：干=高raw 湿=低raw → 映射成 0-100%
  gSoilPct  = safeMap(gSoilRaw, SOIL_RAW_WET, SOIL_RAW_DRY, 100, 0);   // v1.6: 防除零
  gLightRaw = readAverage(PIN_LIGHT);
#if EN_DHT
  TempAndHumidity th = dht.getTempAndHumidity();   // [AR42] 一次读帧同时取两值（原两次读 = 两帧，还可能不一致）
  gHum  = th.humidity;
  gTemp = th.temperature;
  // [AR42] 物理区间过滤：DHT11 接触不良时会吐出通过校验和的近零帧（0.3℃/0%），
  // 照单全收会污染 OLED/CSV/云端。超区间一律置 NAN，走各处已有的 -- 降级路径。
  if (isnan(gHum)  || gHum  <= 0 || gHum  > 100) gHum  = NAN;
  if (isnan(gTemp) || gTemp < -10 || gTemp > 60) gTemp = NAN;
#endif
}

// ---------- v1.4 浮球开关读取：干接点 + 100ms 节流 + 连续 3 次一致消抖 ----------
// 为什么不用内部上拉：干簧管有"湿电流"门槛（小信号型号约 1~10mA），
// 内部 45kΩ 只有 0.07mA，触点氧化后会出现"时通时断"；外部 1kΩ 给到 3.3mA 才稳。
void levelTick() {
#if EN_LEVEL
  unsigned long now = millis();
  if (now - tLevel < LEVEL_INTERVAL_MS) return;
  tLevel = now;

  // 11-18 三测定稿：本颗浮球「没水(=浮子贴杆尖)时闭合」；有水浮起→断开→被 1kΩ 上拉到 HIGH
  // LEVEL_WET_CLOSED=false → 读到 LOW 判"低"。⚠️ 代价：断线=HIGH=判"有水"，非 fail-safe 方向——
  // 若把浮球体机械翻转（恢复无水利断开），应改回 true 恢复断线保护。
  bool rawLow = (digitalRead(PIN_LEVEL) == (LEVEL_WET_CLOSED ? HIGH : LOW));

  if (rawLow == levelLast) {
    if (levelSame < LEVEL_STABLE_N) levelSame++;
  } else {
    levelLast = rawLow;
    levelSame = 1;                              // [AR42] 本次即第 1 次一致；原置 0 导致翻转实际需 N+1 次
  }
  if (levelSame >= LEVEL_STABLE_N) {              // v1.6: 原 >= N-1 实际只等 2 次（200ms），与注释不符
    if (!gLevelReady) {
      gLevelReady = true;
      Serial.printf("[水位] 首次判定：%s（%s）\n",
                    rawLow ? "低" : "正常",
                    LEVEL_WET_CLOSED ? "常开型/有水闭合" : "常闭型/没水闭合");
    }
    if (gLevelLow != rawLow) {
      gLevelLow = rawLow;
      Serial.println(gLevelLow ? "[水位] 变为【低】→ 停泵保护" : "[水位] 恢复【正常】");
    }
  }
#endif
}

// ---------- 串口打印：W1 全部"串口截图"素材都从这里来 ----------
void printSensors() {
  Serial.printf("[数据] 土壤raw=%d 湿度=%d%% | 光照raw=%d", gSoilRaw, gSoilPct, gLightRaw);
#if EN_LEVEL
  Serial.printf(" | 水位=%s", gLevelLow ? "低!!" : "正常");
#endif
#if EN_DHT
  if (!isnan(gTemp) && !isnan(gHum)) Serial.printf(" | 温度=%.1fC 气湿=%.0f%%", gTemp, gHum);
#endif
  Serial.println();
}

// ---------- 状态灯：绿=正常 / 红=缺水 / 红300ms闪=浇水中 / 红100ms快闪=保护冷却 / 红1s慢闪=水位低 ----------
void updateStatusLed() {
  if (waterState == 3) {                        // [AR42] 远程手动浇水：红灯常亮（原漏此态，manualWaterStart 点的灯同拍被覆盖）
    digitalWrite(PIN_LED_R, HIGH);
    digitalWrite(PIN_LED_G, LOW);
    return;
  }
  if (waterState == 1) {                        // 浇水中：红灯 300ms 闪烁
    digitalWrite(PIN_LED_R, (millis() / 300) % 2);
    digitalWrite(PIN_LED_G, LOW);
    return;
  }
  if (waterState == 4) {                        // v1.2 冷却保护：红灯 100ms 快闪（一眼看出"出事了"）
    digitalWrite(PIN_LED_R, (millis() / 100) % 2);
    digitalWrite(PIN_LED_G, LOW);
    return;
  }
#if EN_LEVEL
  if (gLevelLow) {                              // v1.2 水位低：红灯 1s 慢闪，与"缺水常亮"区分
    digitalWrite(PIN_LED_R, (millis() / 1000) % 2);
    digitalWrite(PIN_LED_G, LOW);
    return;
  }
#endif
  digitalWrite(PIN_LED_R, (gSensorReady && gSoilPct < SOIL_THRESHOLD_PCT) ? HIGH : LOW);  // v1.1：0% 也亮红灯
  digitalWrite(PIN_LED_G, (gSoilPct >= SOIL_THRESHOLD_PCT) ? HIGH : LOW);
}

// ---------- 自动浇水状态机：监视 → 浇3秒 → 停30秒复测 → 仍干再浇（最多 6 轮）→ 冷却 ----------
void waterTick() {
#if EN_WATER
  unsigned long now = millis();

  // ---- 状态 4：冷却保护（v1.2）----
  if (waterState == 4) {
    if (now - waterTimer >= COOLDOWN_MS) {
      waterRounds = 0; waterState = 0; waterTimer = now;
      Serial.println("[保护] 冷却结束，恢复自动监测");
    }
    return;
  }

  // ---- 浇水相关状态（1/2/3）：水位过低 → 立即断泵并复位周期（必须覆盖 1/2/3 全部浇水态：只查
  //      状态1 的话，状态2 复测等待 30s / 状态3 手动浇水期间水位跌到低点就无人管——33 秒盲窗）。
  //      按 waterState 判定而非读回继电器电平——状态2 进入前继电器必已断开，
  //      靠 relayIsOn() 门控会让状态2 分支成为死代码，复测期只能"脉冲一拍再停"）----
#if EN_LEVEL
  if (gLevelReady && gLevelLow && waterState >= 1 && waterState <= 3) {
    relayOff();                                   // 状态2 本已断，幂等再断一次无副作用
    Serial.println("[保护] 水位过低，停泵并中止本轮浇水周期");
    waterRounds = 0; waterState = 0; waterTimer = now;
    return;
  }
#endif

  // ---- 状态 3：远程手动浇水（v1.1 非阻塞：期间 MQTT/Web 照常响应）----
  if (waterState == 3) {
    if (now - waterTimer >= manualMs) {
      relayOff(); waterState = 0; waterTimer = now;
      waterRounds = 0;                          // [P28] 补清零：手动打断自动周期后残留计数会让下轮连浇上限提前触发
      digitalWrite(PIN_LED_R, LOW);
      Serial.println("[远程] 手动浇水完成");
    }
    return;
  }

  // ---- 状态 0：监视 ----
  if (waterState == 0) {
    if (!gSensorReady) return;
#if EN_LEVEL
    if (!gLevelReady) return;                   // v1.4：水位还没判稳，先别开泵
    if (gLevelLow) {                            // v1.2：水箱没水就绝不启动，日志 10s 一条防刷屏
      if (now - lastLevelWarn >= 10000) {
        lastLevelWarn = now;
        Serial.println("[保护] 水位过低，暂停自动浇水（请给蓄水瓶补水）");
      }
      return;
    }
#endif
    if (gSoilPct < SOIL_THRESHOLD_PCT) {        // v1.1：去掉 >0 哨兵，0% 也触发
      waterRounds++;
      Serial.printf("[自动] 判定缺水，开始第 %d/%d 轮浇水\n", waterRounds, MAX_ROUNDS_PER_CYCLE);
      relayOn(); waterState = 1; waterTimer = now;
    }
    return;
  }

  // ---- 状态 1：浇水中 ----
  if (waterState == 1) {
    if (now - waterTimer >= WATER_MS) {
      relayOff(); waterState = 2; waterTimer = now;
      Serial.println("[自动] 本轮浇完，30秒后复测");
    }
    return;
  }

  // ---- 状态 2：停水复测 ----
  if (waterState == 2) {
    if (now - waterTimer >= SETTLE_MS) {
      readSensors();                            // 复测（"浇一段—停—复测"策略）
      if (gSoilPct < SOIL_THRESHOLD_PCT) {
        if (waterRounds >= MAX_ROUNDS_PER_CYCLE) {          // v1.2 上限保护
          waterState = 4; waterTimer = now;
          Serial.printf("[保护] 已连浇 %d 轮仍判缺水 —— 传感器可能脱土/线松/故障，停止浇水并冷却 %lu 分钟\n",
                        waterRounds, COOLDOWN_MS / 60000UL);
        } else {
          waterRounds++;                        // 进入下一轮前必须同步计数（漏了这行 → 计数永远为 1 → 连浇上限失效，
                                                // 否则 waterRounds 恒为 1，连浇上限永远够不到（v1.2 保护形同虚设）
          Serial.printf("[自动] 复测仍缺水，再浇第 %d/%d 轮\n", waterRounds, MAX_ROUNDS_PER_CYCLE);
          relayOn(); waterState = 1; waterTimer = now;
        }
      } else {
        Serial.println("[自动] 湿度已恢复，本轮结束");
        waterState = 0; waterRounds = 0;
      }
    }
  }
#endif
}

#if EN_WATER
void manualWaterStart(unsigned long ms) {       // 远程手动浇水启动（v1.1 改非阻塞，实际计时在 waterTick 状态3）
  if (waterState != 0) {                        // [AR42] 原只拒 1/2：状态3 重复 on 会重置计时无限拉长出水；
                                                //   状态4（冷却保护）被放行 → 一条远程 on 击穿 10 分钟防洪冷却并清零轮数
    Serial.println("[远程] 拒绝：浇水/复测/手动/冷却进行中，请稍后再试");
    return;
  }
#if EN_LEVEL
  if (!gLevelReady) {                           // [AR42] 开机后浮球尚未消抖完成（首拍 mqtt 先于 levelTick），
    Serial.println("[远程] 拒绝：水位状态未就绪，请稍后再试");   //   残留 on 消息可在空桶时直接开泵
    return;
  }
  if (gLevelLow) {                              // v1.2：没水就别让泵空转
    Serial.println("[远程] 拒绝：水位过低，请先给蓄水瓶补水");
    return;
  }
#endif
  Serial.println("[远程] 手动浇水开始");
  digitalWrite(PIN_LED_R, HIGH);
  relayOn();
  manualMs = ms; waterState = 3; waterTimer = millis();
}
#endif

#if EN_MQTT
void publishTo(const char* topic, const char* payload) {
  if (mqtt.connected()) mqtt.publish(topic, payload);
}

void mqttCallback(char* topic, byte* payload, unsigned int len) {
  String msg = "";
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim();                                   // v1.1：去首尾空白/换行，防误匹配
  msg.toLowerCase();                            // 巴法云部分客户端发 "ON"/"On"，统一小写再比
  Serial.printf("[MQTT] 收到 %s: %s\n", topic, msg.c_str());
  if (String(topic) == TOPIC_CMD && msg == "on") {   // 精确匹配 on，避免 "online" 等串误触发
#if EN_WATER
    manualWaterStart(MANUAL_WATER_MS);
#endif
    publishTo(TOPIC_CMD, "off");               // 回写 off，防服务器残留消息重复触发
  }
}

void mqttConnect() {                            // [AR42] mqtt.connect 内部是同步 DNS+TCP，并非真非阻塞
  unsigned long now = millis();
  if (mqtt.connected() || now - lastMqttRetry < MQTT_RETRY_MS) return;
#if EN_WATER
  // [AR42] 泵运转期间禁止重连：外网断连时 connect 可阻塞数秒，会把 2s 浇水拖长、
  // 饿死 levelTick/handleClient。宁可这几秒不上云，不能拖泵。
  if (waterState == 1 || waterState == 3) { lastMqttRetry = now; return; }
#endif
  Serial.print("[MQTT] 连接巴法云...");
  bool ok = mqtt.connect(MQTT_UID);             // [P16] MQTT_UID 本就是 const char*，无需 String 中转
  lastMqttRetry = millis();                     // [AR42] 计时放在阻塞调用之后：原来写在前面，
                                                //   一次超时 ≥ 重试间隔时下一拍立即再阻塞，主循环近乎全陷在 connect
  if (ok) {
    Serial.println("成功");
    mqtt.subscribe(TOPIC_CMD);
  } else {
    Serial.printf("失败(rc=%d)，%.0f秒后重试\n", mqtt.state(), MQTT_RETRY_MS / 1000.0);
  }
}

void publishData() {   // 巴法云 App 详情页是「左格标签 / 右格数值」两两配对的网格
                       // 因此报文的每一段必须严格交替：标签#数值#标签#数值…
                       // ⛔ 首字符不能是 #：多出的空段会把整排配对推歪一格（实测首页卡片变 0%|100）
                       // 顺序必须与小程序面板字段顺序一致：土壤/光照/温度/气湿/状态/水位
                       // 2026-11-19 第一次修正：原"字段#值|字段#值"带竖线，竖线漏进显示
                       // App 详情页实测：首段若是纯数字（如 #100#1012）
                       //   则该数字被塞进「标签」位置，第一行显示成 "100 % | 1012" 而无字段名
                       //   正确写法：土壤#100#光照#1012#… 让每个标签落在左格
  String p = "土壤#" + String(gSoilPct) + "#光照#" + String(gLightRaw);
  String human = "土壤=" + String(gSoilPct) + " 光照=" + String(gLightRaw);   // 串口仍打可读版
#if EN_DHT
  if (!isnan(gTemp) && !isnan(gHum)) {          // [P32] 双字段都有效才上报，防 String(NaN) 发出 "nan" 字面量
    p += "#温度℃#" + String(gTemp, 1) + "#气湿%#" + String(gHum, 0);
    human += " 温度=" + String(gTemp, 1) + " 气湿=" + String(gHum, 0);
  } else {
    p += "#温度℃#--#气湿%#--";                  // 面板占位，与 OLED 的 -- 口径一致
    human += " 温度=-- 气湿=--";
  }
#endif
#if EN_WATER
  // 用易懂标签，且与"水位=正常"区分开（巴法云 App 会把首个 # 段塞进标签位）
  const char* st = "待命";          // 湿度够，监视中
  if (waterState == 1) st = "正在浇水";
  else if (waterState == 2) st = "等土吸水";   // 浇完静置 30s 复测
  else if (waterState == 3) st = "远程手动";
  else if (waterState == 4) st = "保护暂停";   // 连浇 6 轮上限，冷却 10 分钟
  p += "#状态#" + String(st);
  human += " 状态=" + String(st);
#endif
#if EN_LEVEL
  p += "#水位#" + String(gLevelLow ? "低" : "正常");
  human += " 水位=" + String(gLevelLow ? "低" : "正常");
#endif
  p += "#";
  publishTo(TOPIC_DATA, p.c_str());
  Serial.println("[MQTT] 上行: " + p + "   (" + human + ")");
}
#endif

#if EN_WEB
// WEB_TOKEN 定义在 config.h（2026-11-24 从这里挪走：原先硬编码且 401 正文回显，等于没有令牌）

void handleRoot() {                             // 局域网保底网页（答辩断网兜底之一）
  if (!server.hasArg("k") || server.arg("k") != WEB_TOKEN) {   // [P24] 无令牌/错令牌 → 401
    server.send(401, "text/plain; charset=utf-8", "401 Unauthorized");   // 正文不回显令牌
    return;
  }
  String h = "<meta charset='utf-8'><h2>智能花房养护站</h2>";
  h += "<p>土壤湿度: " + String(gSoilPct) + "%</p><p>光照raw: " + String(gLightRaw) + "</p>";
#if EN_DHT
  if (!isnan(gTemp) && !isnan(gHum)) h += "<p>温度: " + String(gTemp, 1) + " C | 气湿: " + String(gHum, 0) + "%</p>";
#endif
#if EN_LEVEL
  h += String("<p>水位: ") + (gLevelLow ? "<b style='color:#c00'>过低</b>" : "正常") + "</p>";
#endif
  server.send(200, "text/html", h);
}
#endif

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);   // [P2 修复] 串口读超时 1000→20ms，避免 readStringUntil 阻塞状态机

  // ===== v1.6：继电器电平【第一优先】锁定 =====
  // 必须在任何可能停机的检查之前！否则 EN_WATER=1 时走到下面的标定停机分支，
  // 继电器引脚仍是高阻 → 低电平触发模块可能误吸合 → 泵空转。
  digitalWrite(PIN_RELAY, RELAY_ACTIVE_HIGH ? LOW : HIGH);
  pinMode(PIN_RELAY, OUTPUT);
  relayOff();
  Serial.println("\n===== 智能花房养护站 v1.9 启动 =====");
  Serial.printf("功能开关: DHT=%d OLED=%d WATER=%d LEVEL=%d WIFI=%d MQTT=%d WEB=%d\n",
                EN_DHT, EN_OLED, EN_WATER, EN_LEVEL, EN_WIFI, EN_MQTT, EN_WEB);   // v1.1：排障先看烧的是哪套配置
  Serial.printf("标定: dry=%d wet=%d 缺水阈值=%d%%\n", SOIL_RAW_DRY, SOIL_RAW_WET, SOIL_THRESHOLD_PCT);
#if EN_WATER
  Serial.printf("浇水保护: 最多 %d 轮 / 冷却 %lu 分钟\n", MAX_ROUNDS_PER_CYCLE, COOLDOWN_MS / 60000UL);
#endif
#if EN_LEVEL
  pinMode(PIN_LEVEL, LEVEL_USE_INTERNAL_PULLUP ? INPUT_PULLUP : INPUT);
  Serial.printf("水位检测: 浮球开关 %s | 上拉=%s | 消抖 %d×%lu ms\n",
                LEVEL_WET_CLOSED ? "常开(有水闭合)" : "常闭(没水闭合)",
                LEVEL_USE_INTERNAL_PULLUP ? "内部45k(仅应急)" : "外部1k",
                (int)LEVEL_STABLE_N, LEVEL_INTERVAL_MS);
#endif

  // ===== v1.6 标定合法性【硬停机】=====
  // 旧版只 Serial.println 警告就继续跑 → loop 里 map() 除零 → panic → 无限重启，
  // 串口只能看到一行警告就重启，极难排查。所以直接停机，红灯快闪挂起，不靠串口。
  bool calBad = false;
  if (SOIL_RAW_DRY <= SOIL_RAW_WET) {
    Serial.println("!! [致命] SOIL_RAW_DRY <= SOIL_RAW_WET —— 标定值填反或相等 !!");
    calBad = true;
  }
  if (SOIL_RAW_DRY > 4095 || SOIL_RAW_WET > 4095 || SOIL_RAW_DRY < 0 || SOIL_RAW_WET < 0) {
    Serial.println("!! [致命] 标定值超出 ADC 0..4095 量程 !!");
    calBad = true;
  }
  if (calBad) {
    Serial.println("!! [停机] 已锁定，不进入 loop（防止 map 除零导致无限重启）!!");
    Serial.println("!! [停机] 请改回正确标定值后重新烧录，或先保持 EN_WATER=0 !!");
    pinMode(PIN_LED_R, OUTPUT);
    for (;;) {                                    // 红灯 100ms 快闪 = 「标定非法」专用码
      digitalWrite(PIN_LED_R, (millis() / 100) % 2);
      delay(100);
    }
  }
  if (SOIL_RAW_DRY - SOIL_RAW_WET < 800) {      // 防呆：量程太窄（<800）映射会放大噪声，且多半是标定值填错
    Serial.println("!! [自检警告] 干湿标定差 <800，湿度%会对读数噪声过敏，建议重测标定 !!");
  }

  pinMode(PIN_LED_R, OUTPUT); digitalWrite(PIN_LED_R, LOW);
  pinMode(PIN_LED_G, OUTPUT); digitalWrite(PIN_LED_G, LOW);
  // v1.3 的上电毛刺消除已在 setup 开头完成（v1.6 前移，见上方）

#if EN_DHT
  dht.setup(PIN_DHT, DHTesp::DHT11);
#endif
#if EN_OLED
  // 11-18 加：I2C 扫描（无表环境下的屏诊断——扫到 0x3C 才说明 VCC/GND/SDA/SCL 四线全通）
  Wire.begin(21, 22);
  Wire.setClock(100000);                        // [P35 回退] 400k 下屏能 ACK 但黑屏（11-22 实机暴露），回 100k 保显示
  Serial.print("[I2C] 扫描 0x08–0x77：");
  { uint8_t n = 0;
    for (uint8_t a = 0x08; a <= 0x77; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", a); n++; }
    }
    if (n == 0) Serial.print(" 无设备！依次查 VCC/GND 是否 3.3V、SDA→D21、SCL→D22、屏丝印针序");
    Serial.println();
  }
  u8g2.begin();
  u8g2.enableUTF8Print();
#endif
#if EN_WIFI
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("[WiFi] 连接中");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS) { delay(500); Serial.print("."); }
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("\n[WiFi] 已连接 IP=%s\n", WiFi.localIP().toString().c_str());
  else
    Serial.println("\n[WiFi] 连接失败（确认用2.4GHz热点）——本地功能不受影响");
#endif
#if EN_MQTT
  espClient.setTimeout(2000);                   // [AR42] WiFiClient 连接/读超时 15s→2s（PubSubClient 默认 15s，
  mqtt.setSocketTimeout(2);                     //   外网断连时单次 connect 最长阻塞 15s，拖死浇水与网页）
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
#endif
#if EN_WEB
  server.on("/", handleRoot);
  server.begin();
#endif
  readSensors();
  gSensorReady = true;                          // v1.1：首次读数完成，自动浇水/状态灯从此用真值判断
  logSetup();                                   // 本地 CSV 记录就绪（LittleFS，每 10s 一条）
}

unsigned long tSensor = 0, tOled = 0, tPub = 0;

// ==================== 本地数据记录（2026-11-19 新增）====================
// 背景：巴法云免费版不提供历史数据查询（getmsg 只返回最新 1 条），控制台历史曲线需付费。
// 方案：板端写 LittleFS CSV，48h × 10s ≈ 17280 行 ≈ 700KB（4MB Flash 足够）。
// 导出：串口发 dump → 全量打印；发 clearlog → 清空重来。
File   logFile;
bool   logReady = false;
unsigned long tLog = 0, logCount = 0;

void logSetup() {
  if (!LittleFS.begin(false)) {   // [P1 修复] false=禁止自动格式化，避免掉电损坏后被清空
    Serial.println("[记录] LittleFS 挂载失败（未格式化，数据保留）——本地记录不可用");
    return;
  }
  logFile = LittleFS.open("/gh.csv", "a");
  if (!logFile) { Serial.println("[记录] 打开 /gh.csv 失败"); return; }
  if (logFile.size() == 0) {
    logFile.println("sec,soil_pct,lux,temp,hum,state,level");   // 仅新建时写表头
    logFile.flush();
  } else {
    logFile.println("#BOOT");    // [P3 修复] 重启分隔标记：此后 sec 重新从 0 计
    logFile.flush();
  }
  logReady = true;
  Serial.printf("[记录] 本地记录就绪，已有 %.1f KB\n", logFile.size() / 1024.0);
}

void logTick() {
  if (!logReady) return;
  unsigned long now = millis();
  if (now - tLog < LOG_INTERVAL_MS) return;          // [P21] 独立周期
  tLog = now;
  const char* st = "待命";                     // [P11] 与 MQTT 面板标签保持一致
  if (waterState == 1) st = "正在浇水";
  else if (waterState == 2) st = "等土吸水";
  else if (waterState == 3) st = "远程手动";
  else if (waterState == 4) st = "保护暂停";
  int wr = logFile.printf("%lu,%d,%d,%.1f,%d,%s,%s\n",
                 now / 1000, gSoilPct, gLightRaw,
                 isnan(gTemp) ? -999.0 : gTemp,          // [P4] -999=读失败，区别于真实 0℃
                 isnan(gHum) ? -999 : (int)gHum, st,
#if EN_LEVEL
                 gLevelLow ? "低" : "正常");
#else
                 "--");                                  // [AR42] EN_LEVEL=0 时不假报"正常"
#endif
  if (wr < 0) {                                          // [P5] 写失败（多为空间满）
    if (logCount % 60 == 0) Serial.println("[记录] 写入失败！Flash 可能已满");
  }
  logCount++;
  if (logCount % 6 == 0) logFile.flush();            // 每分钟落盘一次（掉电最多丢 6 条）
  if (logCount % 360 == 0) {                         // 每小时报一次进度
    Serial.printf("[记录] 已存 %lu 条 / %.1f KB\n", logCount, logFile.size() / 1024.0);
  }
}

void logDump() {
#if EN_WATER
  // [AR42] 全量导出在 115200 下可达数十秒同步阻塞；浇水期误发 dump 会把泵锁在吸合态抽干水箱。
  // 先导前断泵复位，宁可中断一轮浇水。
  if (waterState == 1 || waterState == 3) {
    relayOff(); waterState = 0; waterRounds = 0; waterTimer = millis();
    Serial.println("[保护] 导出前强制断泵（dump 会长时间阻塞主循环）");
  }
#endif
  if (logFile) logFile.flush();
  File f = LittleFS.open("/gh.csv", "r");
  if (!f) { Serial.println("[记录] 无文件"); return; }
  size_t n = f.size();
  Serial.printf("===== BEGIN CSV (%u bytes) =====\n", (unsigned)n);
  uint8_t buf[512];
  while (f.available()) { size_t r = f.read(buf, sizeof(buf)); Serial.write(buf, r); }
  f.close();
  Serial.printf("\n===== END CSV =====\n");
}

void loop() {
#if EN_WIFI
  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiRetry >= WIFI_RETRY_MS) {  // v1.1：运行中掉线自动重连
    lastWifiRetry = millis();
    Serial.println("[WiFi] 掉线，尝试重连...");
    WiFi.disconnect();
    WiFi.reconnect();
  }
#endif
#if EN_MQTT
  if (WiFi.status() == WL_CONNECTED) { mqttConnect(); mqtt.loop(); }
#endif
#if EN_WEB
  server.handleClient();
#endif
  waterTick();
  levelTick();                                   // v1.4：干接点采样 + 消抖
  updateStatusLed();

  unsigned long now = millis();
  if (now - tSensor >= SENSOR_INTERVAL_MS) { tSensor = now; readSensors(); printSensors(); }

#if EN_OLED
  if (now - tOled >= OLED_INTERVAL_MS) {
    tOled = now;
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_wqy12_t_gb2312a);   // 中文字体
    // v1.8 两列布局：标签右对齐（末字对齐 x=62 竖线）+ 数值左对齐（x=70）
    // 5 行 y = 14/26/38/50/62 占满 64px 高；行高 12px（wqy12）
    char val[20];
    auto row = [&](int y, const char* label, const char* value) {
      u8g2.drawUTF8(62 - u8g2.getUTF8Width(label), y, label);  // 右对齐
      u8g2.drawUTF8(70, y, value);                              // 左对齐
    };
    snprintf(val, sizeof(val), "%d%%", gSoilPct);
    row(14, "土壤湿度", val);
    snprintf(val, sizeof(val), "%d", gLightRaw);
    row(26, "光照", val);
#if EN_DHT
    if (!isnan(gTemp) && !isnan(gHum)) {
      snprintf(val, sizeof(val), "%.1f℃", gTemp);
      row(38, "气温", val);
      snprintf(val, sizeof(val), "%.0f%%", gHum);
      row(50, "气湿", val);
    } else {
      row(38, "气温", "--");
      row(50, "气湿", "--");
    }
#else
    row(38, "气温", "--");
    row(50, "气湿", "--");
#endif
#if EN_LEVEL
    row(62, "水位", gLevelLow ? "低!!" : "正常");
#else
    row(62, "水位", "--");                               // [AR42] EN_LEVEL=0 不假报"正常"
#endif
    u8g2.sendBuffer();
  }
#endif

#if EN_MQTT
  if (mqtt.connected() && now - tPub >= PUBLISH_INTERVAL_MS) { tPub = now; publishData(); }
#endif
  logTick();

  // 串口命令：dump 导出全部 / clearlog 清空（起表前用）
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n'); cmd.trim();
    if (cmd == "dump") logDump();
    else if (cmd == "formatfs YES") {           // [AR42] 新板/擦过 Flash 的板子 LittleFS.begin(false) 永远挂载失败，
      Serial.println("[记录] 格式化 LittleFS...");   //   原来没有任何初始化入口，本地记录永久瘫痪
      if (logFile) { logFile.close(); }
      logReady = false;
      if (LittleFS.format() && LittleFS.begin(false)) {
        logFile = LittleFS.open("/gh.csv", "a");
        if (logFile) { logFile.println("sec,soil_pct,lux,temp,hum,state,level"); logFile.flush(); logCount = 0; logReady = true; }
      }
      Serial.println(logReady ? "[记录] 格式化完成，记录就绪" : "[记录] 格式化失败");
    }
    else if (cmd == "clearlog") {
      if (logFile) logFile.close();
      LittleFS.remove("/gh.csv");
      logFile = LittleFS.open("/gh.csv", "a");
      if (!logFile) { logReady = false; Serial.println("[记录] 清空后重开失败！本地记录停用（重启或 formatfs 恢复）"); }
      else {
        logReady = true;
        logFile.println("sec,soil_pct,lux,temp,hum,state,level"); logFile.flush();
        logCount = 0;
        Serial.println("[记录] 已清空，重新开始");
      }
    }
  }
}
