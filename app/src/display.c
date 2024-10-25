

#include "display.h"

#include "u8g2.h"
#include <stdio.h>
#include <string.h>

#define DISPLAY_DEFAULT_ADDR 0x78

extern I2C_HandleTypeDef hi2c1;

static uint8_t delay_hw(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int,
                        void *arg_ptr) {
  switch (msg) {
  case U8X8_MSG_DELAY_MILLI: // delay arg_int * 1 milli second
    HAL_Delay(arg_int);
    break;
  default:
    break;
  }
  return 1;
}

#define TX_TIMEOUT 100

static uint8_t stm32_hw_i2c(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int,
                            void *arg_ptr) {
  static uint8_t buf[32];
  static uint8_t buf_idx;

  uint8_t *data;

  switch (msg) {
  case U8X8_MSG_BYTE_SEND:
    data = (uint8_t *)arg_ptr;
    while (arg_int > 0) {
      buf[buf_idx++] = *data;
      data++;
      arg_int--;
    }
    break;
  case U8X8_MSG_BYTE_INIT:
    break;
  case U8X8_MSG_BYTE_SET_DC:
    break;
  case U8X8_MSG_BYTE_START_TRANSFER:
    buf_idx = 0;
    break;
  case U8X8_MSG_BYTE_END_TRANSFER:
    if (HAL_I2C_Master_Transmit(&hi2c1, DISPLAY_DEFAULT_ADDR, buf, buf_idx,
                                TX_TIMEOUT) != HAL_OK) {
      return 0;
    }
    break;
  default:
    return 0;
  }
  return 1;
}
static u8g2_t u8g2;



void display_on(void) { u8g2_SetPowerSave(&u8g2, 0); }

void display_off(void) {
  u8g2_ClearBuffer(&u8g2);
  u8g2_SetPowerSave(&u8g2, 1);
}

#define my_abs(_n) (((_n) < 0) ? -(_n) : (_n))

// 对电压进行格式化，只显示到小数点2位
#define formatVoltage(_buf, _vol)                                              \
  snprintf(_buf, sizeof(_buf), "%d.%03dV", (_vol) / 1000, ((_vol) % 1000))

#define formatTemp(_buf, _temp)                                                \
  snprintf(_buf, sizeof(_buf), "%d.%1d°C", (_temp) / 10, (_temp) % 10)

#define formatPower(_buf, _power)                                              \
                                                                               \
  snprintf(_buf, sizeof(_buf), "%d.%02dW", (int16_t)((_power) / 100),          \
           (uint8_t)(my_abs(_power) % 100))

#define SCREEN_HEIGHT 64
#define SCREEN_WIDTH 128
// 屏幕左右分成两份，左边显示电池组信息，右边显示快充信息
#define SUB_X 80

void mainScreen(const bat_info *info, const dcdc_info *ip2366_info) {
#define START_X SUB_X + 3
#define LEFT 5
  char buf[32];
  u8g2_FirstPage(&u8g2);
  do {
    u8g2_ClearBuffer(&u8g2);
    u8g2_SetDrawColor(&u8g2, 1);
    u8g2_uint_t posY = 0;

    // 屏幕左右分割线
    u8g2_DrawLine(&u8g2, SUB_X, 0, SUB_X, 64);

    {
      u8g2_SetFont(&u8g2, u8g2_font_7x14_tf);
      u8g2_uint_t head_height = u8g2_GetAscent(&u8g2) - u8g2_GetDescent(&u8g2);

      posY = head_height;

      // 左上温度
      formatTemp(buf, info->temp);
      u8g2_DrawUTF8(&u8g2, LEFT, posY, buf);

      // 右上容量百分比
      {
        snprintf(buf, sizeof(buf), "%d%%", info->rsoc);
        u8g2_uint_t w = u8g2_GetUTF8Width(&u8g2, buf);
        u8g2_DrawUTF8(&u8g2, SUB_X - w - 3, posY, buf);
      }

      // 右边快充口状态
      {

        if (ip2366_info->enable) {
          u8g2_DrawUTF8(&u8g2, START_X, posY, "C1");
          char *in_out = NULL;
          // 判断输入输出状态
          if (IP2366_CHG_EN(ip2366_info->state)) {
            in_out = "IN";
          } else if (IP2366_OUTPUT_EN(ip2366_info->state)) {
            in_out = "OUT";
          }

          if (in_out) {
            // 输入/输出状态
            u8g2_uint_t w = u8g2_GetUTF8Width(&u8g2, in_out);
            u8g2_DrawUTF8(&u8g2, SCREEN_WIDTH - w, posY, in_out);
          }
        }
      }

      // 跳过几个像素
      posY += 3;
    }

    {
      // 电压，电流字体，小一些
      u8g2_SetFont(&u8g2, u8g2_font_6x12_tf);
      u8g2_uint_t h = u8g2_GetAscent(&u8g2) - u8g2_GetDescent(&u8g2);

      posY += h;

      // 显示电压，转换为V
      formatVoltage(buf, info->voltage);
      u8g2_DrawUTF8(&u8g2, LEFT, posY, buf);
      // 快充口电压
      if (ip2366_info->enable) {
        formatVoltage(buf, ip2366_info->sys_voltage);
        u8g2_DrawUTF8(&u8g2, START_X, posY, buf);
      }

      posY += h;
      // 电流
      snprintf(buf, sizeof(buf), "%dmA", info->current);
      u8g2_DrawUTF8(&u8g2, LEFT, posY, buf);
      // 快充口电流
      if (ip2366_info->enable) {
        snprintf(buf, sizeof(buf), "%dmA", my_abs(ip2366_info->sys_current));
        u8g2_DrawUTF8(&u8g2, START_X, posY, buf);
      }
      // 额外增加些空间
      posY += 2;
    }
    {
      u8g2_SetFont(&u8g2, u8g2_font_10x20_tf);
      u8g2_uint_t h = u8g2_GetAscent(&u8g2) - u8g2_GetDescent(&u8g2);

      // 忽略10mW以下的小数
      int32_t power = info->voltage * info->current / 10000;
      formatPower(buf, power);
      u8g2_DrawUTF8(&u8g2, LEFT, posY + h, buf);

      if (ip2366_info->enable) {
        formatPower(buf, ip2366_info->sys_power);
        u8g2_SetFont(&u8g2, u8g2_font_7x14_tf);
        u8g2_uint_t h = u8g2_GetAscent(&u8g2) - u8g2_GetDescent(&u8g2);
        u8g2_DrawUTF8(&u8g2, START_X, posY + h, buf);
        // uint8_t n=(uint8_t)((power_2366/(float)my_abs(power))*100);
        // 测试用，显示效率
        // snprintf(buf, sizeof(buf), "%d%%", n);
        // u8g2_DrawUTF8(u8g2, START_X, posY+h+h, buf);
      }
    }
    u8g2_SetFont(&u8g2, u8g2_font_7x14_tf);
    snprintf(buf, sizeof(buf), "%x", info->status);
    u8g2_DrawUTF8(&u8g2, START_X, 62, buf);
  } while (u8g2_NextPage(&u8g2));
}
void display_setup(void) {
  // init ssd1306
  u8g2_Setup_ssd1306_i2c_128x64_noname_f(&u8g2, U8G2_R0, stm32_hw_i2c,
                                         delay_hw);
  u8g2_InitDisplay(&u8g2);
  u8g2_SetPowerSave(&u8g2, 0);
}
