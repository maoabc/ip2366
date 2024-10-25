
#include "main.h"

#include "ip2366.h"
#include "sw_i2c.h"

#define IP2366_DEFAULT_ADDR 0xEA

#define SW_I2C1_SCL_PORT SCL_2366_GPIO_Port
#define SW_I2C1_SDA_PORT SDA_2366_GPIO_Port
#define SW_I2C1_SCL_PIN SCL_2366_Pin
#define SW_I2C1_SDA_PIN SDA_2366_Pin

#define GPIO_SetBits(_GPIOx, _GPIO_Pin)                                        \
  HAL_GPIO_WritePin(_GPIOx, _GPIO_Pin, GPIO_PIN_SET)

#define GPIO_ResetBits(_GPIOx, _GPIO_Pin)                                      \
  HAL_GPIO_WritePin(_GPIOx, _GPIO_Pin, GPIO_PIN_RESET)

#define GPIO_ReadInputDataBit(_GPIOx, _GPIO_Pin)                               \
  HAL_GPIO_ReadPin(_GPIOx, _GPIO_Pin)

static void sda_in_mode(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;

  GPIO_InitStruct.Pin = SW_I2C1_SDA_PIN;
  HAL_GPIO_Init(SW_I2C1_SDA_PORT, &GPIO_InitStruct);
}

static void sda_out_mode(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;

  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

  GPIO_InitStruct.Pin = SW_I2C1_SDA_PIN;
  HAL_GPIO_Init(SW_I2C1_SDA_PORT, &GPIO_InitStruct);
}

static void scl_in_mode(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;

  GPIO_InitStruct.Pin = SW_I2C1_SCL_PIN;
  HAL_GPIO_Init(SW_I2C1_SCL_PORT, &GPIO_InitStruct);
}

static void scl_out_mode(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

  GPIO_InitStruct.Pin = SW_I2C1_SCL_PIN;
  HAL_GPIO_Init(SW_I2C1_SCL_PORT, &GPIO_InitStruct);
}

static int sw_i2c_port_initial(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  // i2c_sw SCL
  GPIO_InitStruct.Pin = SW_I2C1_SCL_PIN;
  HAL_GPIO_Init(SW_I2C1_SCL_PORT, &GPIO_InitStruct);
  // i2c_sw SDA
  GPIO_InitStruct.Pin = SW_I2C1_SDA_PIN;
  HAL_GPIO_Init(SW_I2C1_SDA_PORT, &GPIO_InitStruct);
  return 0;
}

static void delay_us(uint32_t us) {
  if (us >= 1000) {
    HAL_Delay(us / 1000);
    us %= 1000;
  }

  uint32_t us_ticks = HAL_RCC_GetHCLKFreq() / 1000000;
  uint32_t delay_ticks = us * us_ticks;
  int last = SysTick->VAL;
  int curr = last - delay_ticks;
  int val = 0;

  if (curr >= 0) {
    do {
      val = SysTick->VAL;
    } while ((val < last) && (val >= curr));
  } else {
    curr += SysTick->LOAD;
    do {
      val = SysTick->VAL;
    } while ((val <= last) || (val > curr));
  }
}

static int sw_i2c_port_io_ctl(hal_io_opt_e opt) {
  int ret = -1;
  switch (opt) {
  case HAL_IO_OPT_SET_SDA_HIGH:
    GPIO_SetBits(SW_I2C1_SDA_PORT, SW_I2C1_SDA_PIN);
    break;
  case HAL_IO_OPT_SET_SDA_LOW:
    GPIO_ResetBits(SW_I2C1_SDA_PORT, SW_I2C1_SDA_PIN);
    break;
  case HAL_IO_OPT_GET_SDA_LEVEL:
    ret = GPIO_ReadInputDataBit(SW_I2C1_SDA_PORT, SW_I2C1_SDA_PIN);
    break;
  case HAL_IO_OPT_SET_SDA_INPUT:
    sda_in_mode();
    break;
  case HAL_IO_OPT_SET_SDA_OUTPUT:
    sda_out_mode();
    break;
  case HAL_IO_OPT_SET_SCL_HIGH:
    GPIO_SetBits(SW_I2C1_SCL_PORT, SW_I2C1_SCL_PIN);
    break;
  case HAL_IO_OPT_SET_SCL_LOW:
    GPIO_ResetBits(SW_I2C1_SCL_PORT, SW_I2C1_SCL_PIN);
    break;
  case HAL_IO_OPT_GET_SCL_LEVEL:
    ret = GPIO_ReadInputDataBit(SW_I2C1_SCL_PORT, SW_I2C1_SCL_PIN);
    break;
  case HAL_IO_OPT_SET_SCL_INPUT:
    scl_in_mode();
    break;
  case HAL_IO_OPT_SET_SCL_OUTPUT:
    scl_out_mode();
    break;
  default:
    break;
  }
  return ret;
}

static sw_i2c_t sw_i2c_ops = {
    .hal_init = sw_i2c_port_initial,
    .hal_io_ctl = sw_i2c_port_io_ctl,
    .hal_delay_us = delay_us,
};

static int8_t my_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf,
                          uint8_t len) {
  return sw_i2c_read_8addr(&sw_i2c_ops, addr, reg, buf, len);
}

static int8_t my_i2c_write(uint8_t addr, uint8_t reg, const uint8_t *buf,
                           uint8_t len) {
  return sw_i2c_write_8addr(&sw_i2c_ops, addr, reg, buf, len);
}

static void my_set_enable(bool enable) {
  HAL_GPIO_WritePin(INT_2366_GPIO_Port, INT_2366_Pin,
                    enable ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
static bool my_is_enable(void) {
  return HAL_GPIO_ReadPin(INT_2366_GPIO_Port, INT_2366_Pin) == GPIO_PIN_SET;
}

static const i2c_ops ip2366_ops = {.read = my_i2c_read,
                                   .write = my_i2c_write,
                                   .set_enable = my_set_enable,
                                   .is_enable = my_is_enable,
                                   .delay_us = delay_us};

void ip2366_hw_setup(ip2366_chip *chip) {
  sw_i2c_init(&sw_i2c_ops);
  ip2366_i2c_init(chip, IP2366_DEFAULT_ADDR, &ip2366_ops);
}
