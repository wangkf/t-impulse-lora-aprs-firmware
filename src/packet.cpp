#include "pin_defs.h"
#include <Arduino.h>
#include <LoRa.h>
#include <TinyGPS++.h>

// 外部变量声明
extern TinyGPSPlus gps;
extern ConfigData config;
extern float voltage;
extern uint32_t packetMillis;
extern uint32_t lastPacket;
extern uint32_t gpsLastLocation;
extern bool isConfigured;

// 声明函数
extern void setRadioTX(void);
extern void setRadioRX(void);

extern int calculateBatteryPercentage(void);

String generateBasePacket(String callsign, String tocall, String path) {
  String packet = callsign + ">" + tocall;
  if (path != "") {
    packet += "," + path;
  }
  return packet;
}

String generateGPSBeaconPacket(String callsign, String tocall, String path, String overlay, String gps) {
  return generateBasePacket(callsign,tocall,path) + ":!" + overlay + gps;
}

String encondeGPS(double latitude, double longitude, double course, double speed, String symbol, bool altitudeValid, double altitude, bool commentValid, String comment) {
  String encodedGPS = "";
  
  // 编码纬度
  unsigned long latitude_deg = (unsigned long)abs(latitude);
  double latitude_min = (abs(latitude) - latitude_deg) * 60;
  char latitude_str[10];
  sprintf(latitude_str, "%02lu%05.2f", latitude_deg, latitude_min);
  encodedGPS += String(latitude_str);
  encodedGPS += latitude >= 0 ? 'N' : 'S';
  
  // 添加符号
  encodedGPS += symbol;
  
  // 编码经度
  unsigned long longitude_deg = (unsigned long)abs(longitude);
  double longitude_min = (abs(longitude) - longitude_deg) * 60;
  char longitude_str[10];
  sprintf(longitude_str, "%03lu%05.2f", longitude_deg, longitude_min);
  encodedGPS += String(longitude_str);
  encodedGPS += longitude >= 0 ? 'E' : 'W';
  
  // 编码航向和速度
  if (course >= 0 && speed >= 0) {
    char course_str[4];
    sprintf(course_str, "%03d", (int)course);
    encodedGPS += String(course_str);
    
    char speed_str[4];
    sprintf(speed_str, "%03d", (int)speed);
    encodedGPS += String(speed_str);
  }
  
  // 编码高度
  if (altitudeValid && altitude >= 0) {
    encodedGPS += '/';
    char altitude_str[6];
    sprintf(altitude_str, "%05d", (int)altitude);
    encodedGPS += String(altitude_str);
    encodedGPS += 'A';
  }
  
  // 添加注释
  if (commentValid && comment.length() > 0) {
    encodedGPS += comment;
  }
  
  return encodedGPS;
}

extern int packetsSent;
extern void saveAprsStatsToEEPROM();

void sendActualPacket() {
  if (millis() - gpsLastLocation < 30 * 1000) {
    setRadioTX();

    // 创建一个临时缓冲区来存储完整的注释，包括电池信息
    char fullComment[100];
    strcpy(fullComment, config.comment);
    
    if (config.batteryInfo == 1) {
      // 添加电池信息到注释
      strcat(fullComment, " Batt=");
      char voltageStr[10];
      dtostrf(voltage, 4, 2, voltageStr); // 将浮点数转换为字符串
      strcat(fullComment, voltageStr);
      strcat(fullComment, "V");
    }
    
    // 发送APRS数据包
    String newPacket = generateGPSBeaconPacket(String(config.callsign), "APLRT1", String(config.path), String(config.overlay), encondeGPS(gps.location.lat(), gps.location.lng(), gps.course.deg(), gps.speed.knots(), String(config.symbol), false, gps.altitude.feet(), false, "GPS"));
    newPacket += fullComment;

    LoRa.beginPacket();
    LoRa.write('<');
    LoRa.write(0xFF);
    LoRa.write(0x01);
    LoRa.write((const uint8_t *)newPacket.c_str(), newPacket.length());
    LoRa.endPacket();

    // 增加发送数据包计数
    packetsSent++;
    
    // 保存APRS统计数据
    saveAprsStatsToEEPROM();

    if (config.vibration == 1) {
      digitalWrite(MOTOR_PIN, HIGH);
      delay(100);
      digitalWrite(MOTOR_PIN, LOW);
    }

    setRadioRX();

    lastPacket = millis();
  }
}

// Smart beacon算法 - 根据速度动态调整发送间隔
uint16_t calculateSmartBeaconInterval() {
  // 获取当前速度（节）
  double speed = gps.speed.knots();
  uint16_t baseInterval = config.interval;
  
  // 根据速度调整发送间隔
  if (speed < 1) {
    // 静止或几乎静止时，使用最长间隔（最多3倍基础间隔）
    return min((uint16_t)(baseInterval * 3), (uint16_t)900); // 最大间隔不超过900秒
  } else if (speed < 5) {
    // 低速移动时，使用2倍基础间隔
    return min((uint16_t)(baseInterval * 2), (uint16_t)600); // 最大间隔不超过600秒
  } else if (speed < 15) {
    // 中速移动时，使用基础间隔
    return baseInterval;
  } else if (speed < 30) {
    // 高速移动时，使用0.75倍基础间隔
    return max((uint16_t)(baseInterval * 0.75), (uint16_t)30); // 最小间隔不小于30秒
  } else {
    // 超高速移动时，使用0.5倍基础间隔
    return max((uint16_t)(baseInterval * 0.5), (uint16_t)30); // 最小间隔不小于30秒
  }
}

void sendPacket() {
  // 使用Smart beacon计算发送间隔
  uint16_t currentInterval = calculateSmartBeaconInterval();
  
  if ((millis() - packetMillis) > currentInterval * 1000) {
    if (millis() - gpsLastLocation < 30 * 1000) {
      // 注意：sendActualPacket()函数已经增加了packetsSent计数
      // 这里不需要再次增加计数，否则会重复计数
      sendActualPacket();

      String newPacket = generateGPSBeaconPacket(String(config.callsign), "APLRT1", String(config.path), String(config.overlay), encondeGPS(gps.location.lat(), gps.location.lng(), gps.course.deg(), gps.speed.knots(), String(config.symbol), false, gps.altitude.feet(), false, "GPS"));

      newPacket += String(config.comment);
      
      if (config.batteryInfo == 1) {
        newPacket += " Batt=" + String(voltage) + "V";
      }

      LoRa.beginPacket();
      LoRa.write('<');
      LoRa.write(0xFF);
      LoRa.write(0x01);
      LoRa.write((const uint8_t *)newPacket.c_str(), newPacket.length());
      LoRa.endPacket();

      if (config.vibration == 1) {
        digitalWrite(MOTOR_PIN, HIGH);
        delay(100);
        digitalWrite(MOTOR_PIN, LOW);
      }

      setRadioRX();

      lastPacket = millis();
    }

    packetMillis = millis();
  }
}