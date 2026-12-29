#pragma once
#include "chip.h"
void waitus(u32); void waitms(u32); void dog(void); void restart(void); void goodbye(void); u32 power(u32 reg); void poweron(u32 reg, u8 bits); void poweroff(u32 reg, u8 bits);
void board(void); void lamp(u32); void light(u32); void speaker(u32);
void screen(void); void box(u32 x, u32 y, u32 w, u32 h, u16 c); u32 text(u32 x, u32 y, const char *s, u16 c, u16 back, u32 k);
u32 memoryid(void); u32 radioread(u32 reg); u32 radiowrite(u32 reg, u32 v); u32 radiosetup(void); void tune(u32 f); void sound(u32 on); u32 keys(void); u32 volt(u32 ch);
void cable(void); u32 crc(const u8 *p, u32 n); void packet(const u8 *p, u32 n); void send(const char *s); const u8 *hear(u32 *n);
void knob(void); extern int turned;
enum { UP_OK, UP_FLASH, UP_FILE, UP_LOADER, UP_WRITE, UP_VERIFY, UP_PLACE };
u32 update(const char *text, u32 theirs); u32 lookup(void); void peek(u8 *to, u32 a, u32 n); extern u32 flashid, begins, loaderat;
