#include "pin_defs.h"
#include <Arduino.h>

// 外部变量声明
extern ADC_HandleTypeDef hadc;
extern float voltage;
extern uint32_t voltageTotal;
extern uint32_t voltageMillis;
extern uint32_t voltageGetMillis;
extern uint8_t voltageCount;

// 电池参数
#define BATTERY_FULL_VOLTAGE 4.2f
#define BATTERY_EMPTY_VOLTAGE 3.0f
#define BATTERY_LOW_THRESHOLD 3.3f

void readVoltage() {
  HAL_ADC_Start(&hadc);
 
  if (millis() - voltageMillis > 5 && voltageCount < 20) {
    voltageCount++;

    voltageTotal += HAL_ADC_GetValue(&hadc);
    voltageMillis = millis();
  }

  if (millis() - voltageGetMillis > 500) {
    voltageTotal /= voltageCount;

    voltage = (voltageTotal * 3.3 * 2) / 4096;

    voltageGetMillis = millis();
    voltageCount = 0;
    voltageTotal = 0;
  }
}

// 非静态函数，以便外部调用
void MX_ADC_Init(void) {
  ADC_ChannelConfTypeDef sConfig = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  hadc.Instance = ADC1;
  hadc.Init.OversamplingMode = DISABLE;
  hadc.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc.Init.Resolution = ADC_RESOLUTION_12B;
  hadc.Init.SamplingTime = ADC_SAMPLETIME_39CYCLES_5;
  hadc.Init.ScanConvMode = ADC_SCAN_DIRECTION_FORWARD;
  hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc.Init.ContinuousConvMode = ENABLE;
  hadc.Init.DiscontinuousConvMode = DISABLE;
  hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc.Init.DMAContinuousRequests = DISABLE;
  hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc.Init.LowPowerAutoWait = DISABLE;
  hadc.Init.LowPowerFrequencyMode = DISABLE;
  hadc.Init.LowPowerAutoPowerOff = DISABLE;
  if (HAL_ADC_Init(&hadc) != HAL_OK) {
    Error_Handler();
  }
  sConfig.Channel = ADC_CHANNEL_14;
  sConfig.Rank = ADC_RANK_CHANNEL_NUMBER;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK) {
    Error_Handler();
  }
  HAL_ADCEx_Calibration_Start(&hadc, ADC_SINGLE_ENDED);
}

// 计算电池百分比
int calculateBatteryPercentage() {
  float percentage;
  
  if (voltage >= BATTERY_FULL_VOLTAGE) {
    percentage = 100.0f;
  } else if (voltage >= 4.1f) {
    percentage = 90.0f;
  } else if (voltage >= 4.0f) {
    percentage = 80.0f;
  } else if (voltage >= 3.9f) {
    percentage = 70.0f;
  } else if (voltage >= 3.8f) {
    percentage = 60.0f;
  } else if (voltage >= 3.7f) {
    percentage = 50.0f;
  } else if (voltage >= 3.6f) {
    percentage = 40.0f;
  } else if (voltage >= 3.5f) {
    percentage = 30.0f;
  } else if (voltage >= 3.4f) {
    percentage = 20.0f;
  } else if (voltage >= 3.3f) {
    percentage = 10.0f;
  } else {
    percentage = 0.0f;
  }
  
  return (int)percentage;
}

// 获取格式化的电压字符串
String getFormattedVoltage() {
  char voltageStr[6];
  sprintf(voltageStr, "%.2fV", voltage);
  return String(voltageStr);
}

// 检查电池是否电量低
bool isBatteryLow() {
  return (voltage < BATTERY_LOW_THRESHOLD);
}

// 获取电池状态描述
String getBatteryStatus() {
  int percentage = calculateBatteryPercentage();
  
  if (percentage >= 80) {
    return "High";
  } else if (percentage >= 50) {
    return "Medium";
  } else if (percentage >= 20) {
    return "Low";
  } else {
    return "Critical";
  }
}