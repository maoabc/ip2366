
/**
 * 模拟i2c以及smbus协议
 *
 */
#ifndef __SMBUS_H__
#define __SMBUS_H__
#include <stdint.h>
#include "stm32l0xx_ll_gpio.h"


typedef struct {
  GPIO_TypeDef *port;
  uint16_t scl_pin;
  uint16_t sda_pin;
} smbus_ctx;

typedef enum { OK = 0, ADDR_ERR, CMD_ERR, WRITE_ERR, CRC_ERR } smbus_status;

void smbus_init(smbus_ctx *ctx, GPIO_TypeDef *port, uint16_t scl_pin, uint16_t sda_pin);
smbus_status smbus_write_block(const smbus_ctx *ctx, uint8_t slave_addr,
                               uint8_t cmd, uint8_t *dat, uint8_t dat_len);

smbus_status smbus_read_block(const smbus_ctx *ctx, uint8_t slave_addr,
                              uint8_t cmd, uint8_t *dat, uint8_t dat_len);

smbus_status smbus_read_u16(const smbus_ctx *ctx, uint8_t slave_addr,
                           uint8_t cmd, uint16_t *dat);

#endif
