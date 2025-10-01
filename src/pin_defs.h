#ifndef PIN_DEFS_H
#define PIN_DEFS_H

#include <Arduino.h>

// 配置数据结构体
typedef struct {
  char callsign[12];      // 呼号 (11 chars)
  char path[19];          // APRS路径 (18 chars)
  char overlay;           // 覆盖层 (1 char)
  char symbol;            // 符号 (1 char)
  char comment[25];       // 注释 (24 chars)
  uint16_t interval;      // 发送间隔(60-900)
  uint8_t vibration;      // 震动反馈(bool)
  uint8_t batteryInfo;    // 电池信息(bool)
  int8_t timeZoneOffset;  // 时区偏移，默认0
  uint32_t loraFrequency; // LoRa频率
  uint8_t loraSpreadingFactor; // LoRa扩频因子
  uint16_t loraBandwidth; // LoRa带宽
  uint8_t loraCodingRate; // LoRa编码率
  uint8_t loraTxPower;    // LoRa发射功率
} ConfigData;

// APRS统计数据结构体
typedef struct {
  int packetsSent;        // 发送的数据包数量
  int packetsReceived;    // 接收的数据包数量
  float lastRSSI;         // 最后接收的信号强度
  float lastSNR;          // 最后接收的信噪比
  char lastReceivedPacket[120]; // 最后接收的数据包内容
  uint32_t lastPacketTime; // 最后接收数据包的时间
} AprsStatsData;

// APRS接收记录数据结构体
typedef struct {
  char callsign[12];      // 呼号
  double latitude;        // 纬度
  double longitude;       // 经度
  double altitude;        // 高度（英尺）
  double speed;           // 速度（节）
  double course;          // 航向（度）
  char comment[50];       // 注释
  float rssi;             // 信号强度
  float snr;              // 信噪比
  uint32_t receivedTime;  // 接收时间
  bool isValid;           // 记录是否有效
} AprsReceivedRecord;

// GPS
#define GPS_RST_PIN               PB2
#define GPS_RX_PIN                PC11
#define GPS_TX_PIN                PC10
#define GPS_LEVEL_SHIFTER_EN      PC6
#define GPS_BAUD_RATE             115200

// SSD1306
#define IIC_SDA_PIN               PB7
#define IIC_SCL_PIN               PB6
#define OLED_RESET_PIN            PA8

// TOUCH
#define TTP223_VDD_PIN            PA2
#define TOUCH_PIN                 PA0
#define GPS_PWR_ON_PIN            PA3
#define _1_8V_PWR_ON_PIN          PB0
#define CONVERSION_PWR_ON_PIN     PB5
#define BAT_VOLT_PIN              PC4
#define MOTOR_PIN                 PA5

// LORA
#define LORA_RST_PIN              PB10
#define LORA_DIO0_PIN             PB11
#define LORA_DIO1_PIN             PC13
#define LORA_DIO2_PIN             PB9
#define LORA_DIO3_PIN             PB4
#define LORA_DIO4_PIN             PB3
#define LORA_DIO5_PIN             PA15
#define LORA_MOSI_PIN             PB15
#define LORA_MISO_PIN             PB14
#define LORA_SCK_PIN              PB13
#define LORA_NSS_PIN              PB12
#define RADIO_ANT_SWITCH_RXTX_PIN PA1
#define LORA_TCXO_OE_PIN          PD7
#define LORA_OSC_SEL_PIN          PC1

// IIC_ADDRESS
#define SSD1306_ADDR              0x3c
#define ICM20948_ADDR             0x69
#define ICM20648_ADDR             0x68

// CONFIGURATION
#define CONF_BEGIN             0x01
#define CONF_INIT             0x10
#define CONF_READ             0x11
#define CONF_WRITE             0x12
#define CONF_SUBMIT             0xFF

// LORA PARAMETERS
#define LORA_FREQUENCY          433775000  // 433.775MHz
#define LORA_SPREADING_FACTOR   12
#define LORA_SIGNAL_BANDWIDTH   125000     // 125kHz
#define LORA_CODING_RATE        5          // 4/5
#define LORA_TX_POWER           20         // 20dBm

#endif // PIN_DEFS_H