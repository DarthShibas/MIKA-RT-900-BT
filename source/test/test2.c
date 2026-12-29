// MIKA test 2 for the RT-900 BT: MIKA's own update mode, and receiving. Runs from the memory only and never transmits
#include "board.h"
#define BLACK 0
#define WHITE 0xffff
#define GREY 0x9cd3
#define ORANGE 0xfca0
#define GREEN 0x07e0
#define RED 0xf9e7
static char line[80]; static u32 ln;
static void nl(void) { ln = 0; line[0] = 0; }
static void s(const char *t) { while (*t && ln < 76) line[ln++] = *t++; line[ln] = 0; }
static void dec(u32 v) { char b[11]; u32 n = 10; b[10] = 0; do b[--n] = '0' + v % 10, v /= 10; while (v); s(b + n); }
static void hex(u32 v, u32 n) { char b[9]; b[n] = 0; while (n--) b[n] = "0123456789ABCDEF"[v & 15], v >>= 4; s(b); }
static void show(u32 y, u16 c) { while (ln < 26) line[ln++] = ' '; line[26] = 0; text(2, y, line, c, BLACK, 1); }
static void say(void) { send(line); }
static void mhz(u32 f) { dec(f / 100000); s("."); u32 r = f % 100000 / 100; for (u32 k = 100; k; k /= 10) { char c[2] = { '0' + r / k % 10, 0 }; s(c); } }
static const char MARK[] = "MIKA test 2";
static const u32 wx[7] = { 16240000, 16242500, 16245000, 16247500, 16250000, 16252500, 16255000 };
static const char *const name[20] = { "A/B", "side, lower", "side, upper", "#", "EXIT", "*", "0", "VFO/MR", "DOWN", "3", "6", "9", "UP", "2", "5", "8", "OK", "1", "4", "7" };
static u32 ch, loud = 1;
static u32 strength(void) { return radioread(0x67) & 0x1ff; }
static void station(void) { tune(wx[ch]); sound(loud); nl(); mhz(wx[ch]); text(20, 52, line, WHITE, BLACK, 2); }
int main(void)
{
    extern u32 _bss, _end; for (u32 *p = &_bss; p < &_end; p++) *p = 0;
    u32 back = 1; for (u32 i = 0; MARK[i]; i++) back &= ((volatile u8 *)NOTE)[16 + i] == MARK[i];      // did MIKA's own update mode start this?
    u32 o[8] = { PORTA->OUT, PORTB->OUT, PORTC->OUT, PORTD->OUT, PORTA->DIR, PORTB->DIR, PORTC->DIR, PORTD->DIR };
    for (u32 i = 0; i < 32; i++) NOTE[i] = 0;           // so that nothing but Radtel's firmware is started next time
    dog(); board(); speaker(0); screen(); cable();
    box(0, 0, 160, 128, BLACK); text(8, 4, "MIKA TEST 2", ORANGE, BLACK, 2);
    u32 why = 0; if (!back) { text(2, 30, "Update mode is tried...", GREY, BLACK, 1); why = update(MARK); }     // comes back only if it didn't work
    nl(); s(MARK); say();
    nl(); s("update mode "); if (back) s("works: started a second time by MIKA itself"); else { s("didn't work, step "); dec(why); s(", flash "); hex(flashid, 8); } say();
    nl(); s("out"); for (u32 i = 0; i < 4; i++) { s(" "); hex(o[i], 4); } s(" dir"); for (u32 i = 4; i < 8; i++) { s(" "); hex(o[i], 4); } s(" pr"); for (u32 i = 0x8098; i < 0x809f; i++) { s(" "); hex(power(i), 2); } say();
    nl(); s(back ? "Update mode works" : "Update mode: step "); if (!back) dec(why); show(24, back ? GREEN : RED);
    text(2, 34, "Never transmits.", GREY, BLACK, 1); text(2, 108, "UP DOWN station, 0 sound", ORANGE, BLACK, 1); text(2, 118, "Weather radio, listening", GREY, BLACK, 1);
    nl(); s("radio chip 30:"); hex(radioread(0x30), 4); s(" 33:"); hex(radioread(0x33), 4); s(" 43:"); hex(radioread(0x43), 4); s(" 47:"); hex(radioread(0x47), 4); s(" 48:"); hex(radioread(0x48), 4); say();
    nl(); s("weather"); u32 best = 0;
    for (u32 i = 0; i < 7; i++) { tune(wx[i]); for (u32 k = 0; k < 15; k++) waitms(10), dog(); u32 r = strength(); if (r > best) best = r, ch = i; s(" "); dec(r); s("/"); dec(radioread(0x65) & 0x7f); } say();
    nl(); s("strongest "); mhz(wx[ch]); s(", switches "); hex(radioread(0x33), 4); say(); station();
    u32 was = 0, off = 0, ptt = 0, kn = 3, told = 0, heard = 0, m = 0; int steps = 0, shown = 1;
    for (u32 t = 0;; t++) {                             // every turn a tenth of a millisecond, plus what there is to do
        waitus(100);
        u32 n; const u8 *p = hear(&n); if (p && p[0] == 'M' && !heard++) { nl(); s("the computer is heard"); say(); }
        u32 q = PORTA->IN >> 3 & 3;                     // the knob: 3 at rest, over 2 or 1 in between
        if (q != kn) { if (q == 3 && m) steps += m == 1 ? 1 : -1; if (kn == 3) m = q; if (q == 3) m = 0; kn = q; }
        if (t % 10 == 0) { ptt = PORTA->IN & BIT(12) ? 0 : ptt + 1; off = PORTB->IN & BIT(6) ? off + 1 : 0; }           // data on the cable pulls PTT only for a moment
        if (off > 50) { nl(); s("switched off with the knob"); say(); goodbye(); }
        if ((ptt >= 40) != told) { told = !told; nl(); s(told ? "PTT pressed" : "PTT released"); say(); show(98, told ? ORANGE : WHITE); }
        if (t % 200) continue;
        dog(); u32 k = keys(), fresh = k & ~was;
        if (k != was && k) { nl(); s("Key "); for (u32 i = 0; i < 20; i++) if (k >> i & 1) { s(name[i]); s(" "); } say(); show(88, WHITE); }
        was = k; lamp(k >> 1 & 1);
        if (fresh & BIT(12)) ch = (ch + 1) % 7, station();
        if (fresh & BIT(8)) ch = (ch + 6) % 7, station();
        if (fresh & BIT(6)) loud = !loud, sound(loud);
        if (steps != shown) { nl(); s("Knob "); if (steps < 0) s("-"); dec(steps < 0 ? -steps : steps); if (t) say(); show(98, WHITE); shown = steps; }
        if (t % 1000 == 0) {
            u32 r = strength(), w = r > 60 ? (r - 60) * 2 / 3 : 0; if (w > 156) w = 156;
            box(2, 72, 156, 6, 0x2104); if (w) box(2, 72, w, 6, GREEN);
            nl(); s("Signal "); dec(r); s(" noise "); dec(radioread(0x65) & 0x7f); show(80, WHITE);
        }
        if (t % 50000 == 0) { nl(); mhz(wx[ch]); s(" signal "); dec(strength()); s(" noise "); dec(radioread(0x65) & 0x7f); s(" battery "); dec(volt(6)); s(loud ? " sound on" : " sound off"); say(); }
    }
}
