#include "pin_defs.h"
#include "STM32LowPower.h"
#include <Arduino.h>
#include <STM32RTC.h>
#include <TinyGPS++.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <SPI.h>

// 外部变量声明
extern float voltage;
extern U8G2_SSD1306_64X32_1F_F_HW_I2C u8g2;
extern TinyGPSPlus gps;
extern HardwareSerial gpsPort;
extern bool show;
extern uint8_t menuIndex;
extern uint32_t menuMillis;
extern STM32RTC &rtc;

extern bool sendToGPS(const String& command, const String& value = "");
extern void LoRa_Sleep(void);
extern bool LoRa_Init(void);
extern void sendConfig();
extern void saveConfigToEEPROM();
extern void readConfigFromEEPROM();

// 声明MX_ADC_Init函数
extern void MX_ADC_Init(void);

// 声明boardInit函数，解决编译错误
void boardInit(void);

void SSD1306_Init(void) {
  u8g2.begin();
  u8g2.setContrast(0x00); // 初始低亮度
  u8g2.clearBuffer();
  u8g2.setFontMode(1); // Transparent
  u8g2.setFontDirection(0);
  u8g2.setFont(u8g2_font_fub14_tf);
  u8g2.drawStr(2, 18, "APRS");
  u8g2.sendBuffer();
  u8g2.drawFrame(2, 25, 60, 6);

  // 显示一个简短的动画
  for (int i = 0; i < 0xFF; i++) {
    u8g2.setContrast(i);
    u8g2.drawBox(3, 26, (uint8_t)(0.231 * i), 5);
    u8g2.sendBuffer();
  }

  // 调整动画速度
  for (int i = 0; i < 0xFF; i++) {
    u8g2.setContrast(0xFF - i);
    delay(3);
  }
  
  // 最后设置为最高亮度
  u8g2.setContrast(0xFF);
  u8g2.clearBuffer();
  u8g2.sendBuffer();
}

void SSD1306_Sleep(void) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
  u8g2.drawStr(12, 8, "Bye, 73!");
  u8g2.sendBuffer();
  delay(3000);
  u8g2.sleepOn();
}

void GPS_Init(void) {
  gpsPort.begin(GPS_BAUD_RATE);
  pinMode(GPS_LEVEL_SHIFTER_EN, OUTPUT);
  digitalWrite(GPS_LEVEL_SHIFTER_EN, HIGH);
  pinMode(GPS_RST_PIN, GPIO_PULLUP);
  digitalWrite(GPS_RST_PIN, LOW);
  delay(200);
  digitalWrite(GPS_RST_PIN, HIGH);
  delay(500);

  sendToGPS("@GSTP");
  sendToGPS("@BSSL", "0x2EF");
  sendToGPS("@GSOP", "1 1000 0");
  sendToGPS("@GNS", "0x03");

  sendToGPS("@GSR");
}

void GPS_Cold(void) {
  sendToGPS("@GCD");
}

void GPS_Sleep(void) {
  gpsPort.flush();
  sendToGPS("@GSTP");
  sendToGPS("@SLP", "2");
  gpsPort.end();
}

// 根据电池电量获取睡眠模式
uint8_t getSleepModeByBatteryLevel() {
  float batteryVoltage = voltage;
  
  // 如果电池电压低于3.3V，使用最深睡眠模式
  if (batteryVoltage < 3.3) {
    return 3; // 深度睡眠，最长唤醒时间
  }
  // 如果电池电压低于3.7V，使用中度睡眠模式
  else if (batteryVoltage < 3.7) {
    return 2; // 中度睡眠，中等唤醒时间
  }
  // 如果电池电压低于4.0V，使用轻度睡眠模式
  else if (batteryVoltage < 4.0) {
    return 1; // 轻度睡眠，较短唤醒时间
  }
  // 电池电量充足，使用默认睡眠模式
  else {
    return 0; // 默认睡眠模式
  }
}

// 轻睡眠模式 - 快速唤醒
void lightSleepMode() {
  // 保留基本功能，但降低功耗
  LoRa_Sleep();
  SSD1306_Sleep();
  
  // 不关闭GPS电源，但让其进入睡眠模式
  GPS_Sleep();
  
  // 保持一些基本通信功能
  // Serial, SPI, Wire保持开启但降低活动
  
  // 配置引脚为低功耗状态
  pinMode(_1_8V_PWR_ON_PIN, OUTPUT);
  digitalWrite(_1_8V_PWR_ON_PIN, HIGH); // 保持1.8V电源开启以支持快速唤醒
  
  // 进入轻睡眠模式
  LowPower.deepSleep(5000); // 5秒后自动唤醒
}

// 深度睡眠模式 - 最大程度省电
void deepSleepMode(uint8_t sleepMode) {
  GPS_Sleep();
  LoRa_Sleep();
  SSD1306_Sleep();
  pinMode(_1_8V_PWR_ON_PIN, OUTPUT);
  digitalWrite(_1_8V_PWR_ON_PIN, LOW);
  Serial.end();
  SPI.end();
  Wire.end();

  // 简化的ADC处理 - 使用Arduino的analogRead时不需要显式关闭

  pinMode(IIC_SDA_PIN, OUTPUT);
  pinMode(IIC_SCL_PIN, OUTPUT);
  pinMode(_1_8V_PWR_ON_PIN, OUTPUT);
  pinMode(GPS_PWR_ON_PIN, OUTPUT);
  pinMode(BAT_VOLT_PIN, INPUT_ANALOG);
  pinMode(LORA_MISO_PIN, INPUT_ANALOG);
  pinMode(LORA_MOSI_PIN, INPUT_ANALOG);
  pinMode(LORA_SCK_PIN, INPUT_ANALOG);
  pinMode(LORA_NSS_PIN, INPUT_ANALOG);
  pinMode(LORA_DIO0_PIN, INPUT_ANALOG);
  pinMode(LORA_RST_PIN, INPUT_ANALOG);
  pinMode(GPS_RST_PIN, INPUT_ANALOG);
  pinMode(GPS_RX_PIN, INPUT_ANALOG);
  pinMode(GPS_TX_PIN, INPUT_ANALOG);
  pinMode(PB8, INPUT_ANALOG);
  pinMode(PA11, INPUT_ANALOG);
  pinMode(PA12, INPUT_ANALOG);
  pinMode(GPS_LEVEL_SHIFTER_EN, INPUT_ANALOG);
  pinMode(CONVERSION_PWR_ON_PIN, OUTPUT);

  digitalWrite(IIC_SDA_PIN, HIGH);
  digitalWrite(IIC_SCL_PIN, HIGH);
  digitalWrite(_1_8V_PWR_ON_PIN, LOW);
  digitalWrite(GPS_PWR_ON_PIN, LOW);
  digitalWrite(CONVERSION_PWR_ON_PIN, LOW);

  LL_GPIO_LockPin(GPIOB, LL_GPIO_PIN_6 | LL_GPIO_PIN_7);

  // 根据电池电量选择不同的唤醒时间
  switch (sleepMode) {
    case 3: // 电池电量低，最长睡眠
      LowPower.shutdown();
      break;
    case 2: // 电池电量中，中等睡眠
      LowPower.shutdown();
      break;
    default: // 电池电量充足或默认
      LowPower.shutdown();
      break;
  }

  boardInit();
}

void boardSleep(void) {
  // 获取当前电池电量对应的睡眠模式
  uint8_t sleepMode = getSleepModeByBatteryLevel();
  
  // 在OLED上显示睡眠信息
  if (show) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_IPAandRUSLCD_tr);
    u8g2.drawStr(0, 8, "SLEEP MODE");
    char sleepModeStr[2];
    sprintf(sleepModeStr, "%d", sleepMode);
    u8g2.drawStr(0, 16, sleepModeStr);
    
    char battInfo[10];
    sprintf(battInfo, "Batt=%.2fV", voltage);
    u8g2.drawStr(0, 24, battInfo);
    
    u8g2.sendBuffer();
    delay(1000);
  }
  
  // 根据睡眠模式选择不同的睡眠函数
  if (sleepMode == 1) {
    lightSleepMode();
  } else {
    deepSleepMode(sleepMode);
  }
}

void boardInit(void) {
  pinMode(_1_8V_PWR_ON_PIN, OUTPUT);
  pinMode(GPS_PWR_ON_PIN, OUTPUT);
  pinMode(CONVERSION_PWR_ON_PIN, OUTPUT);

  digitalWrite(_1_8V_PWR_ON_PIN, HIGH);
  digitalWrite(GPS_PWR_ON_PIN, HIGH);
  digitalWrite(CONVERSION_PWR_ON_PIN, HIGH);

  pinMode(OLED_RESET_PIN, OUTPUT);
  digitalWrite(OLED_RESET_PIN, HIGH);

  delay(2000);
  Serial.begin(115200);

  Wire.setSCL(IIC_SCL_PIN);
  Wire.setSDA(IIC_SDA_PIN);
  Wire.begin();
  rtc.begin();
  LoRa_Init();
  GPS_Init();
  MX_ADC_Init();
  SSD1306_Init();

  pinMode(BAT_VOLT_PIN, INPUT_ANALOG);
  pinMode(TTP223_VDD_PIN, OUTPUT);
  pinMode(TOUCH_PIN, INPUT);
  digitalWrite(TTP223_VDD_PIN, HIGH);
  pinMode(MOTOR_PIN, OUTPUT);
  digitalWrite(MOTOR_PIN, LOW);
}