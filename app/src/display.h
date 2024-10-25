
#ifndef __DISPLAY_H
#define __DISPLAY_H

#include "main.h"
#include "bm.h"


void display_setup(void);

void display_testDraw( char *text, char *text2, char *text3);

void display_on(void);

void display_off(void);

void mainScreen(const bat_info *info, const dcdc_info *ip2366_info);

#endif
