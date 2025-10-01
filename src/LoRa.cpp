#include "pin_defs.h"
#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <U8g2lib.h>

// 外部变量声明
extern bool show;
extern ConfigData config;

extern U8G2_SSD1306_64X32_1F_F_HW_I2C u8g2;

extern int packetsReceived;
extern float lastRSSI;
extern float lastSNR;
extern String lastReceivedPacket;
extern uint32_t lastPacketTime;

// LoRa寄存器定义
#define REG_LR_TCXO              0x4B
#define RFLR_TCXO_TCXOINPUT_MASK 0xEF
#define RFLR_TCXO_TCXOINPUT_ON   0x10
#define RFLR_TCXO_TCXOINPUT_OFF  0x00 // Default

// 声明函数
extern void sendConfig(void);
extern void saveConfigToEEPROM(void);

void setRadioDirection(bool rx) {
  digitalWrite(RADIO_ANT_SWITCH_RXTX_PIN, rx ? HIGH : LOW);
}

void setRadioTX() {
  setRadioDirection(false);
}

void setRadioRX() {
  setRadioDirection(true);
  LoRa.receive();
}

void LoRa_Sleep(void) {
  LoRa.end();
  GPIO_InitTypeDef GPIO_Struct;
  __HAL_RCC_GPIOD_CLK_ENABLE();
  // for LoRa sx1276 TCXO OE Pin
  GPIO_Struct.Pin = GPIO_PIN_7;
  GPIO_Struct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_Struct.Pull = GPIO_NOPULL;
  GPIO_Struct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_Struct);
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_7, GPIO_PIN_RESET);
}

// 外部函数声明
extern void saveAprsStatsToEEPROM();
extern void parseAndUpdateReceivedPacket(String packet, float rssi, float snr);

// LoRa接收中断处理函数
void onReceive(int packetSize) {
  // 只有在接收模式下才处理
  if (packetSize == 0) return;

  // 读取数据包
  String packet = "";
  while (LoRa.available()) {
    packet += (char)LoRa.read();
  }

  // 获取信号质量信息
  float rssi = LoRa.packetRssi();
  float snr = LoRa.packetSnr();

  // 更新统计数据
  packetsReceived++;
  lastRSSI = rssi;
  lastSNR = snr;
  lastReceivedPacket = packet;
  lastPacketTime = millis();
  
  // 解析APRS数据包并更新接收记录
  parseAndUpdateReceivedPacket(packet, rssi, snr);
  
  // 保存APRS统计数据
  saveAprsStatsToEEPROM();

  // 如果屏幕是显示状态，可以考虑显示收到新数据包的提示
  if (show) {
    // 这里可以添加一个短暂的提示，但为了避免频繁更新屏幕影响其他菜单功能，这里不做具体显示
  }
}

bool LoRa_Init(void) {
  SPI.setMISO(LORA_MISO_PIN);
  SPI.setMOSI(LORA_MOSI_PIN);
  SPI.setSCLK(LORA_SCK_PIN);
  SPI.begin();
  LoRa.setSPI(SPI);
  LoRa.setPins(LORA_NSS_PIN, LORA_RST_PIN, LORA_DIO0_PIN);

  // 如果配置中没有有效的LoRa频率，使用默认值
  uint32_t frequency = config.loraFrequency > 0 ? config.loraFrequency : LORA_FREQUENCY;
  uint8_t spreadingFactor = config.loraSpreadingFactor > 0 ? config.loraSpreadingFactor : LORA_SPREADING_FACTOR;
  uint16_t bandwidth = config.loraBandwidth > 0 ? config.loraBandwidth : LORA_SIGNAL_BANDWIDTH;
  uint8_t codingRate = config.loraCodingRate > 0 ? config.loraCodingRate : LORA_CODING_RATE;
  uint8_t txPower = config.loraTxPower > 0 ? config.loraTxPower : LORA_TX_POWER;

  if (!LoRa.begin(frequency)) {
    return false;
  }

  // 设置LoRa参数
  LoRa.enableCrc();
  LoRa.setTxPower(txPower);
  LoRa.setSpreadingFactor(spreadingFactor);
  LoRa.setSignalBandwidth(bandwidth);
  LoRa.setCodingRate4(codingRate);

  // 设置接收中断回调函数
  LoRa.onReceive(onReceive);

  pinMode(RADIO_ANT_SWITCH_RXTX_PIN, OUTPUT);

  setRadioRX();

  pinMode(LORA_OSC_SEL_PIN, INPUT);
  delay(10);

  int pin_state = digitalRead(LORA_OSC_SEL_PIN);
  if (pin_state == false) {
    uint8_t tcxo = LoRa.readRegister(REG_LR_TCXO) & RFLR_TCXO_TCXOINPUT_MASK;
    LoRa.writeRegister(REG_LR_TCXO, tcxo | RFLR_TCXO_TCXOINPUT_OFF);

    __HAL_RCC_GPIOD_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_Struct;

    // Use for LoRa sx1276 TCXO OE Pin
    GPIO_Struct.Pin = GPIO_PIN_7;
    GPIO_Struct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_Struct.Pull = GPIO_NOPULL;
    GPIO_Struct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOD, &GPIO_Struct);

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_7, GPIO_PIN_SET);
    delay(10);
  }
  return true;
}