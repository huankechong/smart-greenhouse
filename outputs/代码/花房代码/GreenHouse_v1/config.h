#pragma once
/* ============================================================
 *  config.h —— 敏感配置（WiFi / 巴法云凭据）
 *  ⚠️ 本文件含私人信息：
 *     - 交报告 / 发同学 / 传 GitHub 前，把四个值（WIFI_SSID/WIFI_PASS/MQTT_UID/WEB_TOKEN）改回 <...> 占位符
 *     - 自用真值版本只保存在本机和 E 盘私档，不外发
 * ============================================================ */
const char* WIFI_SSID = "<WIFI_SSID>";            // 48h 运行网：领导 CPE（2.4G，2026-11-19 起表用）
const char* WIFI_PASS = "<WIFI_PASS>";           // 48h 运行网密码
const char* MQTT_UID  = "<MQTT_UID>";  // 巴法云私钥（本地真值，禁提交——仓库版必须保持占位符）
const char* WEB_TOKEN = "<WEB_TOKEN>";   // 局域网页令牌（2026-11-24 从 .ino 挪入；旧值 gh48 已随 #49 公开，必须换新）
