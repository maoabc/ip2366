
#ifndef __BM_H__
#define __BM_H__

#include "bq40z50.h"
#include "ip2366.h"
#include <stdint.h>

typedef struct {
  uint16_t voltage; // mV
  uint16_t temp;    // 温度,0.1摄氏度
  int16_t current;  // mA,正为输入，负为输出
  uint8_t rsoc;     // 剩余容量百分比%
  uint16_t status;  
} bat_info;



#define IP2366_CHG_EN(_state0) \
    ((_state0)&(1<<5))

#define IP2366_OUTPUT_EN(_state0) \
    ((_state0)&(1<<3))



typedef struct {
  uint8_t enable;
  uint8_t state;//充电输入输出状态，ip2366 是state_ctl0
  uint16_t sys_voltage; // mV
  uint16_t sys_power; // mW
  int16_t sys_current;  
} dcdc_info;

int8_t get_battery_info(bq40z50_chip *chip, bat_info *info);

int8_t get_ip2366_info(dcdc_info *info);

#endif
