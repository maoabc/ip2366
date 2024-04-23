#ifndef __MY_SEMIHOSTING_H
#define __MY_SEMIHOSTING_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef NDEBUG
//使用semihosting调试
#include <stdio.h>
extern void initialise_monitor_handles(void);

#define LOGD(...) printf(__VA_ARGS__)

#else
#define LOGD(...) ((void)0)
#endif



#ifdef __cplusplus
}
#endif


#endif

