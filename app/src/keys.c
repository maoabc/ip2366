

#include "main.h"
#include "keys.h"

typedef enum { RELEASE, PRESSED } key_state;

uint16_t pressed_count = 0;
key_state key1_pre_state = RELEASE;

key_action key1_action;

void key_scan(void) {
  GPIO_PinState ps = HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin);
  if (ps == GPIO_PIN_RESET) { // 按下为低电平
    pressed_count++;
    key1_pre_state = PRESSED;
  } else if ((key1_pre_state == PRESSED) &&
             (ps == GPIO_PIN_SET)) { // 按下后又释放时触发
    // 稳定检测到一段时间为按下状态，消除抖动，触发长按或者短按
    if (pressed_count > 2000) { // 2s以上
        key1_action=ACT_LONG_PRESSED;
    } else if (pressed_count >= 30) {
        key1_action=ACT_PRESSED;
    }
    key1_pre_state = RELEASE;
  } else { // 重置状态
    pressed_count = 0;
    key1_pre_state = RELEASE;
  }
}

key_action get_key1_action(void){
    key_action act=key1_action;
    key1_action=ACT_NONE;
    return act;
}
