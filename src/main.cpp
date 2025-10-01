#include "pin_defs.h"
#include "STM32LowPower.h"
#include <ICM_20948.h>
#include <LoRa.h>
#include <STM32RTC.h>
#include <TinyGPS++.h>
#include <U8g2lib.h>
#include <EEPROM.h>
#include <math.h>

#define VERSION 0x01

// 函数声明
void menuAPRS(void);
void menuTime(void);
void menuGPS(void);
void menuDate(void);
void menuAPRSStats(void);
void menuReceivedPackets(void);
void menuConfigure(void);
void boardInit(void);
void readConfigFromEEPROM(void);
void clearEEPROM(void);
void sendConfig(void);
void saveConfigToEEPROM(void);
void sendPacket(void);
int getTouchTime(void);
void GPS_Cold(void);
void boardSleep(void);
String generateGPSBeaconPacket(String callsign, String tocall, String path, String overlay, String gps);
void setRadioTX(void);
void setRadioRX(void);
void readVoltage(void);
int calculateBatteryPercentage(void);
String encondeGPS(double latitude, double longitude, double course, double speed, String symbol, bool altitudeValid, double altitude, bool commentValid, String comment);
void parseAndUpdateReceivedPacket(String packet, float rssi, float snr);
void addReceivedRecord(AprsReceivedRecord record);
double calculateDistance(double lat1, double lon1, double lat2, double lon2);
double calculateBearing(double lat1, double lon1, double lat2, double lon2);



// 全局变量
ConfigData config;
bool isConfigured = EEPROM.read(0) == 0x10;

// OLED
U8G2_SSD1306_64X32_1F_F_HW_I2C u8g2(U8G2_R0, OLED_RESET_PIN, IIC_SCL_PIN, IIC_SDA_PIN);
bool show = true;

// GPS
TinyGPSPlus gps;
HardwareSerial gpsPort(GPS_RX_PIN, GPS_TX_PIN);
double gpsLatitude = 0, gpsLongitude = 0;
int gpsSatellites = 0;
uint32_t gpsLastLocation = 0;
bool isFirstFix = true;

// RTC
STM32RTC &rtc = STM32RTC::getInstance();

// Menu
static uint8_t menuFunctionsCount = 6;
typedef void (*funcCallBackTypedef)(void);
funcCallBackTypedef menuFunctions[] = {menuAPRS, menuTime, menuGPS, menuDate, menuAPRSStats, menuReceivedPackets};
uint8_t menuIndex = 0;
uint32_t menuMillis = 0;

// Voltage
ADC_HandleTypeDef hadc;
float voltage = 0;
uint32_t voltageTotal = 0, voltageMillis = 0, voltageGetMillis = 0;
uint8_t voltageCount = 0;

// Packet
uint32_t packetMillis = 0, lastPacket = 0;

// APRS统计数据
AprsStatsData aprsStats;
int packetsSent = 0;
int packetsReceived = 0;
float lastRSSI = 0;
float lastSNR = 0;
String lastReceivedPacket = "";
uint32_t lastPacketTime = 0;

// APRS接收记录（存储最近的5条不同呼号的记录）
#define MAX_RECEIVED_RECORDS 5
AprsReceivedRecord receivedRecords[MAX_RECEIVED_RECORDS];
uint8_t receivedRecordCount = 0;
uint8_t currentRecordIndex = 0;

// 滚动位置变量，用于控制APRS详细信息页的滚动
uint8_t scrollPosition = 0;

extern void readAprsStatsFromEEPROM();
extern void saveAprsStatsToEEPROM();

void repetitionsIncrease(void) {}

void setup() {
  LowPower.begin();
  LowPower.attachInterruptWakeup(TOUCH_PIN, repetitionsIncrease, RISING, DEEP_SLEEP_MODE);

  boardInit();

  if (isConfigured) {
    readConfigFromEEPROM();
    // 读取APRS统计数据
    readAprsStatsFromEEPROM();

    Serial.println(config.callsign);
    Serial.println(config.path);
    Serial.println(config.overlay);
    Serial.println(config.symbol);
    Serial.println(config.comment);
    Serial.println(config.interval);
    Serial.println(config.vibration);
    Serial.println(config.batteryInfo);

    if (config.interval > 900) {
      clearEEPROM();

      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
      u8g2.drawStr(0, 8, "BAD CONFIG");
      u8g2.sendBuffer();

      delay(5000);

      NVIC_SystemReset();
    }

    // 设置LoRa参数
    LoRa.setFrequency(config.loraFrequency);
    LoRa.setCodingRate4(config.loraCodingRate);
    LoRa.setSpreadingFactor(config.loraSpreadingFactor);
    LoRa.setSignalBandwidth(config.loraBandwidth);
    if (config.loraTxPower > 0) {
      LoRa.setTxPower(config.loraTxPower);
    }
  }
}

void loop() {
  // 添加GPS调试信息
  Serial.print("GPS Port Available: ");
  Serial.println(gpsPort.available());
  
  while (gpsPort.available() > 0) {
    // 直接打印接收到的原始GPS数据
    char c = gpsPort.read();
    Serial.write(c);
    
    if (gps.encode(c)) {
      // 当GPS数据更新时，更新全局变量
      Serial.println("GPS data encoded successfully!");
      
      if (gps.location.isValid()) {
        gpsLatitude = gps.location.lat();
        gpsLongitude = gps.location.lng();
        gpsLastLocation = millis();
        gpsSatellites = gps.satellites.value();
        
        // 打印GPS位置信息
        Serial.print("GPS Fix: ");
        Serial.print(gpsLatitude, 6);
        Serial.print(",");
        Serial.println(gpsLongitude, 6);
        Serial.print("Satellites: ");
        Serial.println(gpsSatellites);
        
        // 如果是首次定位成功，或者时间超过30秒没有更新，同步时间到RTC
        if (isFirstFix || (millis() - lastPacket > 30000)) {
          if (gps.date.isValid() && gps.time.isValid()) {
            int year = gps.date.year();
            int month = gps.date.month();
            int day = gps.date.day();
            int hour = gps.time.hour();
            int minute = gps.time.minute();
            int second = gps.time.second();
            
            // 设置RTC时间
            rtc.setTime(hour, minute, second);
            rtc.setDate(day, month, year);
            
            isFirstFix = false;
            
            Serial.print("RTC set to: ");
            Serial.print(year);
            Serial.print("-");
            Serial.print(month);
            Serial.print("-");
            Serial.print(day);
            Serial.print(" ");
            Serial.print(hour);
            Serial.print(":");
            Serial.print(minute);
            Serial.print(":");
            Serial.println(second);
          }
        }
      } else {
        Serial.println("GPS location invalid, keeping last valid position");
        // GPS位置无效时，保留上次有效的位置信息
        // 仅更新卫星数量（可能有变化）
        if (gps.satellites.isValid()) {
          gpsSatellites = gps.satellites.value();
        }
        // 即使位置无效，如果时间有效，也更新RTC时间
        if (!isFirstFix && gps.time.isValid()) {
          int hour = gps.time.hour();
          int minute = gps.time.minute();
          int second = gps.time.second();
          
          // 只更新时间，不更新日期
          rtc.setTime(hour, minute, second);
          
          Serial.print("RTC time updated (no valid date): ");
          Serial.print(hour);
          Serial.print(":");
          Serial.print(minute);
          Serial.print(":");
          Serial.println(second);
        }
      }
    }
  }

  int touchTime = getTouchTime();

  if (touchTime > 3000) {
    if (isConfigured && menuIndex == 2 && !show) {
      digitalWrite(MOTOR_PIN, HIGH);
      delay(200);
      digitalWrite(MOTOR_PIN, LOW);

      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
      u8g2.drawStr(0, 8, "GPS");
      u8g2.drawStr(0, 16, "COLD START");
      u8g2.sendBuffer();

      delay(2000);

      GPS_Cold();
    } else {
      // 在休眠前保存APRS统计数据
      saveAprsStatsToEEPROM();
      boardSleep();
    }
  }

  if (isConfigured) {
    if (touchTime > 1000) {
      digitalWrite(MOTOR_PIN, HIGH);
      delay(100);
      digitalWrite(MOTOR_PIN, LOW);

      show = !show;

      if (!show) {
        u8g2.clearBuffer();
        u8g2.sendBuffer();
      }
    } else if (touchTime > 100 && show) {
      digitalWrite(MOTOR_PIN, HIGH);
      // 移除200ms的延迟，使用更短的脉冲代替
      digitalWrite(MOTOR_PIN, LOW);

      // 检查是否在Received Packets菜单中
      if (menuIndex == 5) {
        // 在Received Packets菜单中，先尝试滚动显示内容
        scrollPosition++;
        
        // 如果滚动到最后一屏或没有更多内容可滚动，则切换到下一条记录
        if (scrollPosition >= 3 || (receivedRecordCount == 1 && scrollPosition >= 1)) {
          scrollPosition = 0; // 重置滚动位置
          
          // 如果有多个记录，则切换到下一条记录
          if (receivedRecordCount > 1) {
            currentRecordIndex++;
            if (currentRecordIndex >= receivedRecordCount) {
              currentRecordIndex = 0;
            }
          }
        }
      } else {
        // 在其他菜单中，切换到下一个菜单
        menuIndex++;
        if (menuIndex >= menuFunctionsCount) {
          menuIndex = 0;
        }
      }
      
      // 重置菜单刷新计时器，以便立即更新显示
      menuMillis = millis();
    }
  }

  if (show) {
    if (isConfigured && menuIndex < menuFunctionsCount) {
      menuFunctions[menuIndex]();
    } else {
      menuConfigure();
    }
  }

  if (isConfigured) {
    sendPacket();
  }

  readVoltage();

  if (Serial.available() > 0) {
    bool flush = false;

    if (Serial.read() == CONF_BEGIN) {
      uint8_t cmd = Serial.read();

      if (cmd == CONF_INIT) {
        Serial.write(CONF_BEGIN);
        Serial.write(CONF_INIT);
        Serial.write(isConfigured ? 0x02 : 0x01);
        Serial.write(VERSION);
        Serial.flush();
      } else if (cmd == CONF_READ) {
        Serial.write(CONF_BEGIN);
        Serial.write(CONF_READ);
        Serial.flush();

        delay(150);

        sendConfig();
        Serial.flush();
      } else if (cmd == CONF_WRITE) {
        Serial.write(CONF_BEGIN);
        Serial.write(CONF_WRITE);
        Serial.flush();

        delay(150);

        while (Serial.available() < sizeof(ConfigData));
        Serial.readBytes((char*)&config, sizeof(ConfigData));

        saveConfigToEEPROM();

        Serial.write(0xFF);
        Serial.flush();
      } else if (cmd == CONF_SUBMIT) {
        EEPROM.write(0, 0x10);

        NVIC_SystemReset();
      } else {
        flush = true;
      }
    } else {
      flush = true;
    }

    if (flush) {
      while (Serial.available() > 0) {
        Serial.read();
      }
    }
  }

}

// 解析APRS数据包并更新接收记录
void parseAndUpdateReceivedPacket(String packet, float rssi, float snr) {
  // 创建一个新的APRS接收记录
  AprsReceivedRecord newRecord;
  memset(&newRecord, 0, sizeof(AprsReceivedRecord));
  newRecord.isValid = false;
  newRecord.rssi = rssi;
  newRecord.snr = snr;
  newRecord.receivedTime = millis();
  
  // 尝试解析APRS数据包
  // 这里是一个简化的解析实现，实际的APRS协议可能更复杂
  int srcCallsignEnd = packet.indexOf('>');
  if (srcCallsignEnd > 0) {
    String callsign = packet.substring(0, srcCallsignEnd);
    callsign.trim();
    strncpy(newRecord.callsign, callsign.c_str(), sizeof(newRecord.callsign) - 1);
    
    // 查找数据包类型（位置报告通常以:!开始）
    int posReportStart = packet.indexOf(":!");
    if (posReportStart > 0) {
      // 提取位置报告部分
      String posReport = packet.substring(posReportStart + 2);
      
      // 简化的位置解析（实际APRS位置格式复杂，这里只处理基本格式）
      // 格式示例：!4825.38N/01136.24E-Test Comment
      
      // 提取纬度
      if (posReport.length() >= 8) {
        String latStr = posReport.substring(0, 8);
        char latDir = latStr.charAt(7);
        double latDeg = latStr.substring(0, 2).toDouble();
        double latMin = latStr.substring(2, 7).toDouble();
        newRecord.latitude = latDeg + latMin / 60.0;
        if (latDir == 'S') newRecord.latitude = -newRecord.latitude;
        
        // 提取符号表和符号
        if (posReport.length() >= 10) {
          char symbolTable = posReport.charAt(8);
          char symbol = posReport.charAt(9);
          
          // 提取经度
          if (posReport.length() >= 18) {
            String lonStr = posReport.substring(10, 18);
            char lonDir = lonStr.charAt(7);
            double lonDeg = lonStr.substring(0, 3).toDouble();
            double lonMin = lonStr.substring(3, 8).toDouble();
            newRecord.longitude = lonDeg + lonMin / 60.0;
            if (lonDir == 'W') newRecord.longitude = -newRecord.longitude;
            
            // 尝试提取航向、速度和高度
            if (posReport.length() >= 24) {
              String courseSpeed = posReport.substring(19, 24);
              if (courseSpeed.length() >= 3) {
                newRecord.course = courseSpeed.substring(0, 3).toDouble();
              }
              if (courseSpeed.length() >= 6) {
                newRecord.speed = courseSpeed.substring(3, 6).toDouble();
              }
            }
            
            // 尝试提取高度
            int altitudeStart = posReport.indexOf('/');
            if (altitudeStart > 0 && posReport.length() > altitudeStart + 6) {
              String altStr = posReport.substring(altitudeStart + 1, altitudeStart + 6);
              newRecord.altitude = altStr.toDouble();
            }
            
            // 提取注释
            int commentStart = posReport.indexOf('-');
            if (commentStart > 0) {
              String comment = posReport.substring(commentStart + 1);
              comment.trim();
              strncpy(newRecord.comment, comment.c_str(), sizeof(newRecord.comment) - 1);
            }
            
            newRecord.isValid = true;
          }
        }
      }
    }
  }
  
  // 如果解析成功，添加到接收记录
  if (newRecord.isValid) {
    addReceivedRecord(newRecord);
  }
}

// 添加新的接收记录到记录数组
void addReceivedRecord(AprsReceivedRecord record) {
  // 检查是否已经存在相同呼号的记录
  int existingIndex = -1;
  for (int i = 0; i < receivedRecordCount; i++) {
    if (strcmp(receivedRecords[i].callsign, record.callsign) == 0) {
      existingIndex = i;
      break;
    }
  }
  
  if (existingIndex >= 0) {
    // 如果存在相同呼号的记录，更新它
    receivedRecords[existingIndex] = record;
  } else {
    // 如果不存在，添加新记录
    if (receivedRecordCount < MAX_RECEIVED_RECORDS) {
      // 如果还有空间，直接添加
      receivedRecords[receivedRecordCount++] = record;
    } else {
      // 如果没有空间，替换最旧的记录
      // 找到最早的记录的索引
      uint32_t oldestTime = receivedRecords[0].receivedTime;
      int oldestIndex = 0;
      for (int i = 1; i < MAX_RECEIVED_RECORDS; i++) {
        if (receivedRecords[i].receivedTime < oldestTime) {
          oldestTime = receivedRecords[i].receivedTime;
          oldestIndex = i;
        }
      }
      receivedRecords[oldestIndex] = record;
    }
  }
  
  // 重置当前记录索引，确保显示最新的记录
  currentRecordIndex = 0;
}

// 计算两个坐标之间的距离（千米）
double calculateDistance(double lat1, double lon1, double lat2, double lon2) {
  // 使用Haversine公式计算两点之间的距离
  const double R = 6371.0; // 地球半径（千米）
  
  // 将角度转换为弧度
  double lat1Rad = radians(lat1);
  double lon1Rad = radians(lon1);
  double lat2Rad = radians(lat2);
  double lon2Rad = radians(lon2);
  
  // 计算差值
  double dLat = lat2Rad - lat1Rad;
  double dLon = lon2Rad - lon1Rad;
  
  // Haversine公式
  double a = pow(sin(dLat / 2), 2) + cos(lat1Rad) * cos(lat2Rad) * pow(sin(dLon / 2), 2);
  double c = 2 * atan2(sqrt(a), sqrt(1 - a));
  
  return R * c;
}

// 计算两个坐标之间的方位角（度）
double calculateBearing(double lat1, double lon1, double lat2, double lon2) {
  // 将角度转换为弧度
  double lat1Rad = radians(lat1);
  double lon1Rad = radians(lon1);
  double lat2Rad = radians(lat2);
  double lon2Rad = radians(lon2);
  
  // 计算差值
  double dLon = lon2Rad - lon1Rad;
  
  // 计算方位角
  double y = sin(dLon) * cos(lat2Rad);
  double x = cos(lat1Rad) * sin(lat2Rad) - sin(lat1Rad) * cos(lat2Rad) * cos(dLon);
  double bearing = atan2(y, x);
  
  // 将弧度转换为度并调整到0-360范围
  bearing = degrees(bearing);
  if (bearing < 0) {
    bearing += 360;
  }
  
 return bearing;
}