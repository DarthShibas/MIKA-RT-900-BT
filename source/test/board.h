#pragma once
#include "chip.h"
void waitus(u32); void waitms(u32); void dog(void); u32 power(u32 reg); void board(void); void lamp(u32); void light(u32);
void screen(void); void box(u32 x, u32 y, u32 w, u32 h, u16 c); u32 text(u32 x, u32 y, const char *s, u16 c, u16 back, u32 k);
u32 memoryid(void); u32 radioread(u32 reg); u32 keys(void); u32 volt(u32 ch); void cable(void); void send(const char *); u32 hear(void);
