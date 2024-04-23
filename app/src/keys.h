
#ifndef __KEYS_H__
#define __KEYS_H__
typedef enum{
    ACT_NONE,
    ACT_PRESSED,
    ACT_LONG_PRESSED
} key_action;

void key_scan(void);

key_action get_key1_action(void);


#endif
