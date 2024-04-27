
#include "main.h"

#include "sw_i2c/sw_i2c.h"

#define SW_I2C1_SCL_PORT GPIOA
#define SW_I2C1_SDA_PORT GPIOA
#define SW_I2C1_SCL_PIN SMBC_Pin
#define SW_I2C1_SDA_PIN SMBD_Pin

// 引脚置位
static void GPIO_SetBits(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin) {
  HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_SET);
}

// 引脚复位
static void GPIO_ResetBits(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin) {
  HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_RESET);
}

// 读引脚状态
static uint8_t GPIO_ReadInputDataBit(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin) {
  return (uint8_t)HAL_GPIO_ReadPin(GPIOx, GPIO_Pin);
}

// SDA引脚切换输入模式
static void sda_in_mode(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = SW_I2C1_SDA_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;

  HAL_GPIO_Init(SW_I2C1_SDA_PORT, &GPIO_InitStruct);
}

// SDA引脚切换输出模式
static void sda_out_mode(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  GPIO_InitStruct.Pin = SW_I2C1_SDA_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

  HAL_GPIO_Init(SW_I2C1_SDA_PORT, &GPIO_InitStruct);
}

// SCL引脚切换输入模式
static void scl_in_mode(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  GPIO_InitStruct.Pin = SW_I2C1_SCL_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;

  HAL_GPIO_Init(SW_I2C1_SCL_PORT, &GPIO_InitStruct);
}

// SCL引脚切换输出模式
static void scl_out_mode(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = SW_I2C1_SCL_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

  HAL_GPIO_Init(SW_I2C1_SCL_PORT, &GPIO_InitStruct);
}

static int sw_i2c_port_initial(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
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

  uint32_t us_ticks = HAL_RCC_GetHCLKFreq() / 1000000; // 1us所需计数值
  uint32_t delay_ticks = us * us_ticks;                // 延时所需计数值
  int last = SysTick->VAL;                             // 初始计数值
  int curr = last - delay_ticks;                       // 结束计数值
  int val = 0;                                         // 当前计数值

  if (curr >= 0) {
    // 如果结束值大于0则正常计数到结束即可
    do {
      val = SysTick->VAL;
    } while ((val < last) && (val >= curr));
  } else {
    // 如果结束值小于0，说明当前计数值需要递减到0后，从重装载值再继续递减结束值
    curr += SysTick->LOAD;
    do {
      val = SysTick->VAL;
    } while ((val <= last) || (val > curr));
  }
}

static int sw_i2c_port_io_ctl(hal_io_opt_e opt, void *param) {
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

static sw_i2c_t bq40z50_i2c = {
    .hal_init = sw_i2c_port_initial,
    .hal_io_ctl = sw_i2c_port_io_ctl,
    .hal_delay_us = delay_us,
};

void bq40z50_i2c_init(void) { SW_I2C_initial(&bq40z50_i2c); }

#define BQ40Z50_ADDR 0x16
#define READ_DELAY 2

static uint8_t calculate_crc8(uint8_t *message,
                              uint8_t len) { // CRC-8校验 X8+X2+X+1
  uint8_t crc = 0;
  while (len--) {
    crc ^= (*message++);
    for (uint8_t i = 0; i < 8; i++) {
      if (crc & 0x80)
        crc = (crc << 1) ^ 0x07;
      else
        crc <<= 1;
    }
  }
  return crc;
}

typedef enum { OK = 0, READ_ERR, CRC_ERR } status;



static status read_u16(uint8_t addr, uint8_t cmd, uint16_t *out) {
  *out = 0;
  //最后一个byte效验
  uint8_t message[6] = {0};
  message[0] = addr;
  message[1] = cmd;
  message[2] = addr + 1;
  if (SW_I2C_Read_8addr(&bq40z50_i2c, BQ40Z50_ADDR, cmd, &message[3], 3) != 1) {
      return READ_ERR;
  }
  if (message[5] != calculate_crc8(message, 5)) {
      return CRC_ERR;
  }
  *out = (message[4] << 8) | message[3];
  return OK;
}

int16_t bq_read_temp(void) {
  uint16_t t;
  HAL_Delay(READ_DELAY);
  if(read_u16(BQ40Z50_ADDR, 0x08, &t)!=OK){
  }
  return (int16_t)(t - 2731.5);
}

uint16_t bq_read_voltage(void) {
  uint16_t v;
  HAL_Delay(READ_DELAY);
  read_u16(BQ40Z50_ADDR, 0x09, &v);
  return v;
}

int32_t bq_read_current(void) {
  uint16_t i;
  HAL_Delay(READ_DELAY);
  read_u16(BQ40Z50_ADDR, 0x0A, &i);
  // 如果大电流需要相关转换

  return (int16_t)i;
}

uint8_t bq_read_RelativeStateOfCharge(void) {
  uint16_t p;
  HAL_Delay(READ_DELAY);
  read_u16(BQ40Z50_ADDR, 0x0D, &p);
  return (uint8_t)p;
}

uint16_t bq_read_FullChargeCapacity(void) {
  uint16_t cap;
  HAL_Delay(READ_DELAY);
  read_u16(BQ40Z50_ADDR, 0x10, &cap);
  return cap;
}
