
#include "bm.h"
#include "main.h"

extern ip2366_chip ip2366;

int8_t get_battery_info(bq40z50_chip *chip, bat_info *info) {
  info->voltage = bq_read_voltage(chip);
  info->current = bq_read_current(chip);
  info->rsoc = bq_read_RelativeStateOfCharge(chip);
  info->temp = bq_read_temp(chip);
  info->status = bq_read_BatteryStatus(chip);
  return 0;
}

#define IS_2366_ENABLE()                                                       \
  (HAL_GPIO_ReadPin(INT_2366_GPIO_Port, INT_2366_Pin) == GPIO_PIN_SET)

int8_t get_ip2366_info(dcdc_info *info) {
  info->enable=0;
  if (IS_2366_ENABLE()) {
    info->enable = 1;
    info->state = ip2366_read_state0(&ip2366);

    info->sys_voltage = ip2366_read_sys_voltage(&ip2366);
    info->sys_current = ip2366_read_sys_current(&ip2366);
    info->sys_power = ip2366_read_sys_power(&ip2366);
  }
  return 0;
}
