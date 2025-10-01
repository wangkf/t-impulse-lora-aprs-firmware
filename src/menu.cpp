#include "pin_defs.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <STM32RTC.h>

// 外部变量声明
extern U8G2_SSD1306_64X32_1F_F_HW_I2C u8g2;
extern STM32RTC &rtc;
extern ConfigData config;
extern int gpsSatellites;
extern double gpsLatitude;
extern double gpsLongitude;
extern float voltage;
extern uint32_t menuMillis;

extern int calculateBatteryPercentage();
extern String getFormattedVoltage();
extern bool isBatteryLow();
extern String getBatteryStatus();

void menuConfigure(void) {
  if ((millis() - menuMillis) > 1000) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
    u8g2.setCursor(0, 8);
    u8g2.print("PLEASE");
    u8g2.setCursor(0, 24);
    u8g2.print("CONFIGURE");
    u8g2.sendBuffer();
  
    menuMillis = millis();
  }
}


void menuAPRS(void) {
  if ((millis() - menuMillis) > 500) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
    u8g2.setCursor(0, 8);
    u8g2.print(config.callsign);
    u8g2.print(" ");

    int percentage = calculateBatteryPercentage();

    u8g2.setCursor(0, 24);
    // 使用新的getFormattedVoltage函数获取格式化的电压
    u8g2.print(getFormattedVoltage());
    u8g2.print(" ");
    u8g2.print(percentage);
    u8g2.print("%");

    // 如果电池电量低，显示警告标志
    if (isBatteryLow()) {
      u8g2.drawFrame(52, 0, 12, 8);  // 绘制一个小方框作为警告标志
    }

    u8g2.sendBuffer();
  
    menuMillis = millis();
  }
}

void menuTime(void) {
  if ((millis() - menuMillis) > 100) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_fub14_tf); // 使用大号字体显示时间
    
    // 获取当前时间
    int hours = rtc.getHours();
    int minutes = rtc.getMinutes();
    
    // 应用配置的时区偏移
    int adjustedHours = hours + config.timeZoneOffset;
    
    // 处理跨日情况
    if (adjustedHours < 0) {
      adjustedHours += 24;
    } else if (adjustedHours >= 24) {
      adjustedHours -= 24;
    }
    
    // 居中显示时间，格式为HH:MM
    char timeStr[6];
    sprintf(timeStr, "%02d:%02d", adjustedHours, minutes);
    // 计算居中位置
    int strWidth = u8g2.getStrWidth(timeStr);
    int xPos = (64 - strWidth) / 2;
    u8g2.setCursor(xPos, 24); // Y位置设为24以确保文字在屏幕中显示完整
    u8g2.print(timeStr);
    u8g2.sendBuffer();

    menuMillis = millis();
  }
}

void menuGPS(void) {
  if (millis() - menuMillis > 500) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
    u8g2.drawStr(0, 8, "GPS loc.");

    u8g2.setCursor(0, 16);
    u8g2.print(F("Satt. ="));
    u8g2.setCursor(48, 16);
    u8g2.print(gpsSatellites);

    u8g2.setCursor(0, 24);
    u8g2.print(F("Lat="));
    u8g2.print(gpsLatitude);

    // 在小屏幕上可能无法完全显示经度，这里进行适当裁剪
    char lngStr[10];
    dtostrf(gpsLongitude, 8, 4, lngStr);
    u8g2.setCursor(0, 32);
    u8g2.print(F("Lng="));
    u8g2.print(lngStr);
    u8g2.sendBuffer();

    menuMillis = millis();
  }
}

// 显示完整日期时间的菜单
void menuDate(void) {
  if ((millis() - menuMillis) > 1000) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
    
    // 获取当前日期时间
    int year = rtc.getYear() + 2000; // 假设rtc.getYear()返回的是年份减去2000的值
    int month = rtc.getMonth();
    int day = rtc.getDay();
    int hours = rtc.getHours();
    int minutes = rtc.getMinutes();
    int seconds = rtc.getSeconds();
    
    // 应用配置的时区偏移
    int adjustedHours = hours + config.timeZoneOffset;
    int adjustedDay = day;
    
    // 处理跨日情况
    if (adjustedHours < 0) {
      adjustedHours += 24;
      adjustedDay--;
    } else if (adjustedHours >= 24) {
      adjustedHours -= 24;
      adjustedDay++;
    }
    
    // 显示日期，格式为YYYY-MM-DD
    char dateStr[11];
    sprintf(dateStr, "%04d-%02d-%02d", year, month, adjustedDay);
    u8g2.setCursor(0, 16);
    u8g2.print(dateStr);
    
    // 显示时间，格式为HH:MM:SS
    char timeStr[9];
    sprintf(timeStr, "%02d:%02d:%02d", adjustedHours, minutes, seconds);
    u8g2.setCursor(0, 32);
    u8g2.print(timeStr);
    
    u8g2.sendBuffer();
    menuMillis = millis();
  }
}

// 显示APRS收发概况的菜单
extern int packetsSent;
extern int packetsReceived;
extern float lastRSSI;
extern float lastSNR;

void menuAPRSStats(void) {
  if ((millis() - menuMillis) > 2000) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
    
    // 显示发送和接收的数据包数量
    u8g2.setCursor(0, 8);
    u8g2.print("APRS Stats");
    
    u8g2.setCursor(0, 16);
    u8g2.print(F("Sent="));
    u8g2.print(packetsSent);
    
    u8g2.setCursor(0, 24);
    u8g2.print(F("Recv="));
    u8g2.print(packetsReceived);
    
    // 显示最后接收的信号质量
    if (lastRSSI != 0) {
      u8g2.setCursor(0, 32);
      u8g2.print("RSSI="),
      u8g2.print(lastRSSI);
    }
    
    u8g2.sendBuffer();
    menuMillis = millis();
  }
}

// 显示收到的APRS信息的菜单
extern String lastReceivedPacket;
extern uint32_t lastPacketTime;

// 外部变量声明
extern AprsReceivedRecord receivedRecords[];
extern uint8_t receivedRecordCount;
extern uint8_t currentRecordIndex;
extern double gpsLatitude;
extern double gpsLongitude;
extern double calculateDistance(double lat1, double lon1, double lat2, double lon2);
extern double calculateBearing(double lat1, double lon1, double lat2, double lon2);

// 定义滚动状态变量
extern uint8_t scrollPosition; // 滚动位置，由Main.cpp中的触摸处理逻辑控制

// 显示完整的APRS记录信息，支持滚动
void menuReceivedPackets(void) {
  if ((millis() - menuMillis) > 500) { // 提高刷新频率以便更好地响应触摸
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
    
    // 检查是否有接收到的数据包
    if (receivedRecordCount > 0) {
      // 显示当前记录的索引和总记录数
      char recordIndexStr[10];
      sprintf(recordIndexStr, "%d/%d", currentRecordIndex + 1, receivedRecordCount);
      u8g2.setCursor(48, 8);
      u8g2.print(recordIndexStr);
      
      // 获取当前要显示的记录
      AprsReceivedRecord record = receivedRecords[currentRecordIndex];
      
      // 根据滚动位置显示不同的信息
        switch (scrollPosition) {
          case 0: {
            // 第一屏：基本信息
            // 显示呼号
            u8g2.setCursor(0, 8);
            u8g2.print(record.callsign);
            
            // 显示接收时间（相对时间）
            uint32_t timeElapsed = millis() - record.receivedTime;
            int minutesAgo = timeElapsed / 60000;
            int secondsAgo = (timeElapsed % 60000) / 1000;
            
            char timeStr[10];
            if (minutesAgo > 0) {
              sprintf(timeStr, "%dm ago", minutesAgo);
            } else {
              sprintf(timeStr, "%ds ago", secondsAgo);
            }
            u8g2.setCursor(0, 16);
            u8g2.print(timeStr);
            
            // 显示信号质量
            char signalStr[15];
            sprintf(signalStr, "R:%.1fdBm S:%.1fdB", record.rssi, record.snr);
            u8g2.setCursor(0, 24);
            u8g2.print(signalStr);
            
            // 如果本设备已有定位信息，显示距离和方向
            if (gpsLatitude != 0 && gpsLongitude != 0) {
              double distance = calculateDistance(gpsLatitude, gpsLongitude, record.latitude, record.longitude);
              double bearing = calculateBearing(gpsLatitude, gpsLongitude, record.latitude, record.longitude);
              
              char distanceStr[15];
              if (distance < 1.0) {
                sprintf(distanceStr, "%.0fm", distance * 1000);
              } else if (distance < 1000.0) {
                sprintf(distanceStr, "%.1fkm", distance);
              } else {
                sprintf(distanceStr, "%.0fkm", distance);
              }
              
              // 在屏幕上绘制方向箭头
              int arrowX = 52; // 箭头的中心点X坐标
              int arrowY = 28; // 箭头的中心点Y坐标
              int arrowSize = 6; // 箭头的大小
              
              // 计算箭头的端点
              int endX = arrowX + arrowSize * cos(radians(bearing));
              int endY = arrowY - arrowSize * sin(radians(bearing));
              
              // 绘制箭头线
              u8g2.drawLine(arrowX, arrowY, endX, endY);
              
              // 绘制箭头的头部（简化版）
              u8g2.drawPixel(endX, endY);
              
              // 显示距离
              u8g2.setCursor(30, 32);
              u8g2.print(distanceStr);
            }
            break;
          }
          
          case 1: {
            // 第二屏：位置信息
            u8g2.setCursor(0, 8);
            u8g2.print("Location");
            
            // 显示纬度
            char latStr[20];
            if (record.latitude != 0) {
              sprintf(latStr, "Lat:%.5f", record.latitude);
            } else {
              strcpy(latStr, "Lat:--");
            }
            u8g2.setCursor(0, 16);
            u8g2.print(latStr);
            
            // 显示经度
            char lonStr[20];
            if (record.longitude != 0) {
              sprintf(lonStr, "Lon:%.5f", record.longitude);
            } else {
              strcpy(lonStr, "Lon:--");
            }
            u8g2.setCursor(0, 24);
            u8g2.print(lonStr);
            
            // 显示高度（如果有）
            char altStr[20];
            if (record.altitude != 0) {
              sprintf(altStr, "Alt:%.0fft", record.altitude);
            } else {
              strcpy(altStr, "Alt:--");
            }
            u8g2.setCursor(0, 32);
            u8g2.print(altStr);
            break;
          }
          
          case 2: {
            // 第三屏：移动信息和注释
            u8g2.setCursor(0, 8);
            u8g2.print("Movement");
            
            // 显示速度（如果有）
            char speedStr[20];
            if (record.speed != 0) {
              sprintf(speedStr, "Spd:%.1fknots", record.speed);
            } else {
              strcpy(speedStr, "Spd:--");
            }
            u8g2.setCursor(0, 16);
            u8g2.print(speedStr);
            
            // 显示航向（如果有）
            char courseStr[20];
            if (record.course != 0) {
              sprintf(courseStr, "Course:%.0fdeg", record.course);
            } else {
              strcpy(courseStr, "Course:--");
            }
            u8g2.setCursor(0, 24);
            u8g2.print(courseStr);
            
            // 显示注释（如果有）
            if (strlen(record.comment) > 0) {
              u8g2.setCursor(0, 32);
              // 截取部分注释以适应屏幕
              char shortComment[16];
              strncpy(shortComment, record.comment, 15);
              shortComment[15] = '\0';
              u8g2.print(shortComment);
            }
            break;
          }
        }
      
      // 显示滚动指示器，提示用户可以继续滚动
      if (scrollPosition < 2) {
        // 绘制向下箭头指示可以滚动
        u8g2.drawLine(60, 30, 64, 36);
        u8g2.drawLine(64, 36, 68, 30);
      }
      
    } else {
      u8g2.setCursor(0, 16);
      u8g2.print("No packets");
      u8g2.setCursor(0, 24);
      u8g2.print("received yet");
    }
    
    u8g2.sendBuffer();
    menuMillis = millis();
  }
}