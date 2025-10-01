#include "pin_defs.h"
#include <Arduino.h>
#include <EEPROM.h>
#include <U8g2lib.h>

// 外部变量声明
extern ConfigData config;
extern bool isConfigured;
extern AprsStatsData aprsStats;
extern U8G2_SSD1306_64X32_1F_F_HW_I2C u8g2;
extern int packetsSent;
extern int packetsReceived;
extern float lastRSSI;
extern float lastSNR;
extern String lastReceivedPacket;
extern uint32_t lastPacketTime;

void clearEEPROM() {
  for (int i = 0; i < 512; i++) {
    EEPROM.write(i, 0);
  }
  // 有些平台不支持commit方法，可能需要根据平台调整
  #if defined(ESP8266) || defined(ESP32)
    EEPROM.commit();
  #endif
  isConfigured = false;
}

void readConfigFromEEPROM() {
  EEPROM.get(1, config);
}

void saveConfigToEEPROM() {
  EEPROM.put(1, config);
  EEPROM.write(0, 0x10);
  // 有些平台不支持commit方法，可能需要根据平台调整
  #if defined(ESP8266) || defined(ESP32)
    EEPROM.commit();
  #endif
  isConfigured = true;
}

void readAprsStatsFromEEPROM() {
  // 从EEPROM读取APRS统计数据
  EEPROM.get(200, aprsStats);
  
  // 更新全局变量
  packetsSent = aprsStats.packetsSent;
  packetsReceived = aprsStats.packetsReceived;
  lastRSSI = aprsStats.lastRSSI;
  lastSNR = aprsStats.lastSNR;
  
  // 将char数组转换回String
  if (aprsStats.lastReceivedPacket[0] != '\0') {
    lastReceivedPacket = String(aprsStats.lastReceivedPacket);
  }
  
  lastPacketTime = aprsStats.lastPacketTime;
}

void saveAprsStatsToEEPROM() {
  // 更新统计数据结构体
  aprsStats.packetsSent = packetsSent;
  aprsStats.packetsReceived = packetsReceived;
  aprsStats.lastRSSI = lastRSSI;
  aprsStats.lastSNR = lastSNR;
  
  // 将String转换为char数组
  if (lastReceivedPacket.length() > 0) {
    lastReceivedPacket.toCharArray(aprsStats.lastReceivedPacket, sizeof(aprsStats.lastReceivedPacket));
  } else {
    aprsStats.lastReceivedPacket[0] = '\0';
  }
  
  aprsStats.lastPacketTime = lastPacketTime;
  
  // 保存到EEPROM
  EEPROM.put(200, aprsStats);
  // 有些平台不支持commit方法，可能需要根据平台调整
  #if defined(ESP8266) || defined(ESP32)
    EEPROM.commit();
  #endif
}

void sendConfig() {
  Serial.write((uint8_t*)&config, sizeof(ConfigData));
}