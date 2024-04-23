
#include "bm.h"
#include "main.h"

int8_t get_battery_info(smbus_ctx *ctx, bat_info *info) {
  info->voltage = bq_read_voltage(ctx);
  info->current = bq_read_current(ctx);
  info->rsoc = bq_read_RelativeStateOfCharge(ctx);
  info->temp = bq_read_temp(ctx);
  return 0;
}

#define IS_2366_ENABLE()                                                       \
  (HAL_GPIO_ReadPin(INT_2366_GPIO_Port, INT_2366_Pin) == GPIO_PIN_SET)

int8_t get_ip2366_info(dcdc_info *info) {
  info->enable=0;
  if (IS_2366_ENABLE()) {
    info->enable = 1;
    info->state = ip2366_read_state0();

    info->sys_voltage = ip2366_read_sys_voltage();
    info->sys_current = ip2366_read_sys_current();
    info->sys_power = ip2366_read_sys_power();
  }
  return 0;
}
