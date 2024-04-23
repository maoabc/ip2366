
#ifndef __BQ40Z50__
#define __BQ40Z50__
#include <stdint.h>
#include "smbus.h"


//读取温度，0.1°C
int16_t bq_read_temp(smbus_ctx *ctx);

//电池组电压，mV
uint16_t bq_read_voltage(smbus_ctx *ctx);

//当前电流，mA
int32_t bq_read_current(smbus_ctx *ctx);

//剩余电量,%
uint8_t bq_read_RelativeStateOfCharge(smbus_ctx *ctx);

//电池组总容量，根据配置单位为mAh或cWh
uint16_t bq_read_FullChargeCapacity(smbus_ctx *ctx);




#endif
