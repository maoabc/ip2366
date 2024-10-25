

#include "bq40z50.h"
#include "main.h"
#include "smbus.h"

static void my_smbus_init(void) {}

//  IO端口方向设置为输出
static void bq_sda_out(void) {
  GPIO_InitTypeDef GPIO_InitStruct;
  GPIO_InitStruct.Pin = SMBD_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(SMBD_GPIO_Port, &GPIO_InitStruct);
}

// IO端口方向设置为输入
static void bq_sda_in(void) {
  GPIO_InitTypeDef GPIO_InitStruct;
  GPIO_InitStruct.Pin = SMBD_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(SMBD_GPIO_Port, &GPIO_InitStruct);
}

static void bq_io_ctrl(smbus_io_state state) {
  switch (state) {
  case SMBUS_SET_SDA_LOW:
    HAL_GPIO_WritePin(SMBD_GPIO_Port, SMBD_Pin, GPIO_PIN_RESET);
    break;
  case SMBUS_SET_SDA_HIGH:
    HAL_GPIO_WritePin(SMBD_GPIO_Port, SMBD_Pin, GPIO_PIN_SET);
    break;
  case SMBUS_SET_SCL_LOW:
    HAL_GPIO_WritePin(SMBC_GPIO_Port, SMBC_Pin, GPIO_PIN_RESET);
    break;
  case SMBUS_SET_SCL_HIGH:
    HAL_GPIO_WritePin(SMBC_GPIO_Port, SMBC_Pin, GPIO_PIN_SET);
    break;
  }
}

static uint8_t bq_io_get_state(smbus_io_get_state state) {
  switch (state) {
  case SMBUS_GET_SCL:
    return HAL_GPIO_ReadPin(SMBC_GPIO_Port, SMBC_Pin) == GPIO_PIN_SET;
  case SMBUS_GET_SDA:
    return HAL_GPIO_ReadPin(SMBD_GPIO_Port, SMBD_Pin) == GPIO_PIN_SET;
  }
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

static const sw_smbus bq_smbus = {
    .init = my_smbus_init,
    .sda_out = bq_sda_out,
    .sda_in = bq_sda_in,
    .io_set_state = bq_io_ctrl,
    .io_get_state = bq_io_get_state,
    .delay_us = delay_us,
};

static int8_t my_read_u16(uint8_t addr, uint8_t reg, uint16_t *val) {
  return smbus_read_u16(&bq_smbus, addr, reg, val);
}

static int8_t my_write(uint8_t addr, uint8_t reg, uint8_t *val, uint8_t len) {
  return smbus_write(&bq_smbus, addr, reg, val, len);
}

static const smbus_ops ops = {
    .read_u16 = my_read_u16,
    .write = my_write,
    .delay_us = delay_us,
};

void bq40z50_hw_setup(bq40z50_chip *chip) {
  smbus_init(&bq_smbus);
  bq_init(chip, BQ_DEFAULT_ADDR, &ops);
}
