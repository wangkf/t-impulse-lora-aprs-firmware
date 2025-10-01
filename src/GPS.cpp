#include <Arduino.h>
#include <TinyGPS++.h>

// 外部变量声明
extern TinyGPSPlus gps;
extern HardwareSerial gpsPort;
extern double gpsLatitude;
extern double gpsLongitude;
extern int gpsSatellites;
extern uint32_t gpsLastLocation;
extern bool isFirstFix;
extern uint32_t lastPacket;

extern void sendActualPacket(void);

bool sendToGPS(const String& command, const String& value = "") {
  gpsPort.flush();

  if (value != "") {
    gpsPort.print(command);
    gpsPort.print(" ");
    gpsPort.println(value);
  } else {
    gpsPort.println(command);
  }

  uint32_t smap = millis() + 500;
  while (millis() < smap) {
    if (gpsPort.available() > 0) {
      if (gpsPort.find("Done")) {
        return true;
      }
    }
  }

  return false;
}


// 从GPS时间转换到RTC时间的辅助函数
tm calcFromGPSToRTC(int year, int month, int day) {
#include <time.h>
  struct tm timeinfo;
  timeinfo.tm_year = year - 1900; // RTC年份从1900开始
  timeinfo.tm_mon = month - 1;    // RTC月份从0开始
  timeinfo.tm_mday = day;
  timeinfo.tm_hour = 0;
  timeinfo.tm_min = 0;
  timeinfo.tm_sec = 0;
  return timeinfo;
}