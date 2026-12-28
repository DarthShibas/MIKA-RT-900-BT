// MIKA test 1 for the RT-900 BT: screen, keys, lamp, radio chip, voltages and cable. Runs from the memory only and never transmits
#include "board.h"
#define BLACK 0
#define WHITE 0xffff
#define GREY 0x9cd3
#define ORANGE 0xfca0
#define GREEN 0x07e0
static char line[80]; static u32 ln;
static void nl(void) { ln = 0; line[0] = 0; }
static void s(const char *t) { while (*t && ln < 76) line[ln++] = *t++; line[ln] = 0; }
static void dec(u32 v) { char b[11]; u32 n = 10; b[10] = 0; do b[--n] = '0' + v % 10, v /= 10; while (v); s(b + n); }
static void hex(u32 v, u32 n) { char b[9]; b[n] = 0; while (n--) b[n] = "0123456789ABCDEF"[v & 15], v >>= 4; s(b); }
static void show(u32 y, u16 c) { while (ln < 26) line[ln++] = ' '; line[26] = 0; text(2, y, line, c, BLACK, 1); }
static void say(void) { send(line); }
static u8 last[8];
int main(void)
{
    extern u32 _bss, _end; for (u32 *p = &_bss; p < &_end; p++) *p = 0;
    u32 a = PORTA->IN, b = PORTB->IN, c = PORTC->IN, d = PORTD->IN, di = PORTA->DIR, dj = PORTB->DIR;     // how the start program leaves the pins
    u32 m[4]; for (u32 i = 0; i < 4; i++) m[i] = REG(0x1e5118 + 4 * i);
    for (u32 i = 0; i < 32; i++) NOTE[i] = 0;           // so that nothing but Radtel's firmware is started next time
    dog(); board(); screen(); cable();
    box(0, 0, 160, 128, BLACK); text(8, 4, "MIKA TEST 1", ORANGE, BLACK, 2);
    text(2, 24, "Runs from the memory only.", GREY, BLACK, 1); text(2, 34, "Never transmits.", GREY, BLACK, 1);
    text(2, 108, "Press each key once", ORANGE, BLACK, 1);
    text(2, 118, "Switch off: Radtel is back", GREY, BLACK, 1);
    nl(); s("MIKA test 1"); say();
    nl(); s("pins A "); hex(a, 4); s(" B "); hex(b, 4); s(" C "); hex(c, 4); s(" D "); hex(d, 4); s(" dir A "); hex(di, 4); s(" B "); hex(dj, 4); say();
    nl(); s("clock"); for (u32 i = 0; i < 7; i++) { s(" "); hex(REG(0x1e0000 + 4 * i), 8); } say();
    nl(); s("pll "); hex(REG(0x1e0040), 8); s(" "); hex(REG(0x1e0044), 8); s(" iomap"); for (u32 i = 0; i < 4; i++) { s(" "); hex(m[i], 8); } say();
    nl(); s("core "); hex(REG(0x101000), 8); s(" emu "); hex(REG(0x10f0d0), 8); s(" dog "); hex(power(0x80), 2); s(" ana"); for (u32 i = 0; i < 6; i++) { s(" "); hex(power(i), 2); } say();
    nl(); s("memory chip "); hex(memoryid(), 6); say();
    static const u8 regs[] = { 0x00, 0x01, 0x02, 0x30, 0x33, 0x36, 0x37, 0x3e, 0x48, 0x65, 0x67, 0x7f };
    for (u32 i = 0; i < sizeof regs; i++) { if (i % 6 == 0) { nl(); s("radio chip"); } s(" "); hex(regs[i], 2); s(":"); hex(radioread(regs[i]), 4); if (i % 6 == 5) say(); }
    u32 was = ~0u, side = ~0u, pings = 0, beat = 0, lamps = 0;
    for (u32 t = 0;; t++) {                             // about 50 times a second
        dog(); u32 k = keys(), o = !(PORTA->IN & BIT(12)) | (PORTA->IN >> 3 & 1) << 1 | (PORTA->IN >> 4 & 1) << 2 | (PORTB->IN >> 6 & 1) << 3;
        if (k != was) {
            nl(); s("Keys"); for (u32 i = 0; i < 20; i++) if (k >> i & 1) { s(" "); dec(i); }
            say(); if (!k) s(" -"); show(48, WHITE);
            u32 fresh = k & ~(was == ~0u ? 0 : was);
            for (u32 i = 0; i < 20; i++) if (fresh >> i & 1) { for (u32 j = 0; j < 7; j++) last[j] = last[j + 1]; last[7] = i + 1; }
            nl(); s("Last"); for (u32 i = 0; i < 8; i++) if (last[i]) { s(" "); dec(last[i] - 1); } show(58, WHITE);
            was = k;
        }
        if (o != side) { nl(); s("PTT "); s(o & 1 ? "ON " : "off"); s(" knob "); dec(o >> 1 & 1); dec(o >> 2 & 1); s(" switch "); dec(o >> 3); say(); show(68, o & 1 ? ORANGE : WHITE); side = o; }
        lamps = k >> 1 & 1; lamp(lamps); light(!(k >> 2 & 1));
        if (t % 50 == 0) {                              // once a second
            u32 v0 = volt(0), v6 = volt(6), rs = radioread(0x67) & 0x1ff, no = radioread(0x65) & 0x7f;
            nl(); s("Volt PA1 "); dec(v0); s(" PB3 "); dec(v6); if (t % 250 == 0) say(); show(78, WHITE);
            nl(); s("Radio chip "); dec(rs); s(" noise "); dec(no); if (t % 250 == 0) say(); show(88, WHITE);
            if (t % 500 == 0) { nl(); s("beat "); dec(beat++); say(); }
        }
        u32 h = 0; for (u32 i = 0; i < 190; i++) { waitus(100); u32 q = hear(); if (q) h = q; }     // one byte takes a millisecond
        if (h) { pings++; nl(); s("Computer heard: "); dec(pings); say(); show(98, GREEN); }
    }
}
