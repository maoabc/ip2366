#include "bq40z50.h"

#define BQ_ADDR 0x16

#define READ_DELAY 2

int16_t bq_read_temp(smbus_ctx *ctx) {
  uint16_t t = 0;
  HAL_Delay(READ_DELAY);
  smbus_read_u16(ctx, BQ_ADDR, 0x08, &t);
  return (int16_t)(t - 2731.5);
}

uint16_t bq_read_voltage(smbus_ctx *ctx) {
  uint16_t v = 0;
  HAL_Delay(READ_DELAY);
  smbus_read_u16(ctx, BQ_ADDR, 0x09, &v);
  return v;
}

int32_t bq_read_current(smbus_ctx *ctx) {
  uint16_t i = 0;
  HAL_Delay(READ_DELAY);
  smbus_read_u16(ctx, BQ_ADDR, 0x0A, &i);
  // 如果大电流需要相关转换

  return (int16_t)i;
}

uint8_t bq_read_RelativeStateOfCharge(smbus_ctx *ctx) {
  uint16_t p = 0;
  HAL_Delay(READ_DELAY);
  smbus_read_u16(ctx, BQ_ADDR, 0x0D, &p);
  return (uint8_t)p;
}

uint16_t bq_read_FullChargeCapacity(smbus_ctx *ctx) {
  uint16_t cap = 0;
  HAL_Delay(READ_DELAY);
  smbus_read_u16(ctx, BQ_ADDR, 0x10, &cap);
  return (uint8_t)cap;
}
