#include "pin_defs.h"
#include <Arduino.h>

// 触摸相关变量
static bool touchState = false;
static unsigned long touchStart = 0;
static unsigned long touchTime = 0;

int getTouchTime() {
  bool currentState = digitalRead(TOUCH_PIN) == HIGH;
  unsigned long currentMillis = millis();
  
  if (currentState != touchState) {
    touchState = currentState;
    
    if (currentState) {
      // 触摸开始
      touchStart = currentMillis;
    } else {
      // 触摸结束，计算持续时间
      touchTime = currentMillis - touchStart;
      return touchTime;
    }
  }
  
  return 0; // 没有触摸事件
}