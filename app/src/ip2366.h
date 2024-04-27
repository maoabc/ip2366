#ifndef __IP2366_I2C_H__
#define __IP2366_I2C_H__

#include <stdint.h>

void ip2366_i2c_init(void);


//type c 接口处电压，mV
uint16_t ip2366_read_sys_voltage(void);

// type c 接口处电流,mA
uint16_t ip2366_read_sys_current(void);

//功率,mW
uint16_t ip2366_read_sys_power(void);

uint8_t ip2366_read_typec_state(void);

uint8_t ip2366_read_state0(void);



#endif //__IP2366_I2C_H__


