// MIKA test 3 for the RT-900 BT: MIKA's own update mode, now with the places read from the radio itself, and weather radio. Runs from the memory only and never transmits.
// The radio's speaker is off while the plug is in its socket. So what is reported meanwhile is kept, and goes to the computer when the plug is back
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
static void sign(int v) { if (v < 0) s("-"); dec(v < 0 ? -v : v); }
static void show(u32 y, u16 c) { while (ln < 26) line[ln++] = ' '; line[26] = 0; text(2, y, line, c, BLACK, 1); }
static void mhz(u32 f) { dec(f / 100000); s("."); u32 r = f % 100000 / 100; for (u32 k = 100; k; k /= 10) { char c[2] = { '0' + r / k % 10, 0 }; s(c); } }
// --- the report. now: turns of the main loop, about a tenth of a millisecond each. The computer says something every two seconds
#define KEPT 48u
#define GONE 45000u
static u32 now, heardat, away; static struct { u32 at; char s[80]; } kept[KEPT]; static u32 nkept;
static void say(void)
{
    u32 k = nkept++ % KEPT; kept[k].at = now; for (u32 i = 0; i < 80; i++) kept[k].s[i] = line[i];
    if (!away) send(line);
}
static void back(void)   // the computer is there again: all since it was heard last
{
    u32 n = nkept, i = n > KEPT ? n - KEPT : 0; send("The plug was out. Meanwhile:");
    for (; i < n; i++) if (kept[i % KEPT].at >= heardat) send(kept[i % KEPT].s);
    send("The plug is in again"); away = 0;
}
static const char MARK[] = "MIKA test 3";
static const char *const why[] = { "", "flash memory", "file", "loader", "writing or restart", "reading back", "place" };
static const u32 wx[7] = { 16240000, 16242500, 16245000, 16247500, 16250000, 16252500, 16255000 };
static const char *const name[20] = { "A/B", "side, lower", "side, upper", "#", "EXIT", "*", "0", "VFO/MR", "DOWN", "3", "6", "9", "UP", "2", "5", "8", "OK", "1", "4", "7" };
static u32 ch, loud = 1;
static u32 strength(void) { return radioread(0x67) & 0x1ff; }
static void station(void) { tune(wx[ch]); sound(loud); nl(); mhz(wx[ch]); text(20, 46, line, WHITE, BLACK, 2); }
static void where(void) { u8 b[12]; s("begins "); hex(begins, 5); s(" loader "); hex(loaderat, 5); s(" flash "); hex(flashid, 8); if (!loaderat) for (u32 a = 0; a < 2; a++) { s(a ? " / " : " head "); peek(b, a * 4096, 12); for (u32 i = 0; i < 12; i++) hex(b[i], 2); } }
static void plug(void) { text(2, 104, away ? "OK  I HEAR IT CLEARLY     " : "PULL THE PLUG OUT TO      ", ORANGE, BLACK, 1); text(2, 114, away ? "*   I DON'T. 0 SOUND      " : "LISTEN, PUT IT BACK LATER ", ORANGE, BLACK, 1); }
int main(void)
{
    extern u32 _bss, _end; for (u32 *p = &_bss; p < &_end; p++) *p = 0;
    u32 second = 1; for (u32 i = 0; MARK[i]; i++) second &= ((volatile u8 *)NOTE)[16 + i] == MARK[i];       // did MIKA's own update mode start this?
    u32 theirs = NOTE[20];                              // where the note says this program is
    for (u32 i = 0; i < 32; i++) NOTE[i] = 0;           // so that nothing but Radtel's firmware is started next time
    dog(); board(); speaker(0); screen(); cable();
    box(0, 0, 160, 128, BLACK); text(8, 4, MARK, ORANGE, BLACK, 2);
    u32 bad = 0; if (!second) { text(2, 26, "Update mode is tried...", GREY, BLACK, 1); bad = update(MARK, theirs); } else lookup();       // update comes back only if it didn't work
    nl(); s(MARK); say();
    nl(); s("update mode "); if (second) s("works: started a second time by MIKA itself"); else { s("didn't work, step "); dec(bad); s(", "); s(why[bad]); } say();
    nl(); s("place "); hex(theirs, 5); s(" "); where(); say();
    nl(); s(second ? "Update mode works" : "Update mode: step "); if (!second) dec(bad); show(24, second ? GREEN : RED);
    text(2, 34, "Never transmits.", GREY, BLACK, 1); plug();
    u32 wrong = radiosetup(); tune(wx[0]);
    nl(); s("radio chip 0:"); hex(radioread(0), 4); s(" 30:"); hex(radioread(0x30), 4); s(" 33:"); hex(radioread(0x33), 4); s(" 37:"); hex(radioread(0x37), 4); s(" 43:"); hex(radioread(0x43), 4); s(" 48:"); hex(radioread(0x48), 4); s(" different "); dec(wrong); say();
    nl(); s("weather"); u32 best = 0;
    for (u32 i = 0; i < 7; i++) { tune(wx[i]); for (u32 k = 0; k < 20; k++) waitms(10), dog(); u32 r = strength(); if (r > best) best = r, ch = i; s(" "); dec(r); s("/"); dec(radioread(0x65) & 0x7f); } say();
    nl(); s("strongest "); mhz(wx[ch]); s(", switches "); hex(radioread(0x33), 4); say(); station();
    u32 was = 0, off = 0, ptt = 0, told = 0; int shown = 0; turned = 0;
    for (u32 t = 0;; t++) {                             // every turn a tenth of a millisecond, plus what there is to do
        waitus(100); knob(); now++;
        u32 n; const u8 *p = hear(&n); if (p && p[0] == 'M') { if (away) back(), plug(); heardat = now; }
        if (!away && now - heardat > GONE) { away = 1; plug(); }
        if (t % 10 == 0) { ptt = PORTA->IN & BIT(12) ? 0 : ptt + 1; off = PORTB->IN & BIT(6) ? off + 1 : 0; }           // data on the cable pulls PTT only for a moment
        if (off > 50) { nl(); s("switched off with the knob"); say(); goodbye(); }
        if ((ptt >= 40) != told) { told = !told; nl(); s(told ? "PTT pressed" : "PTT released"); say(); show(94, told ? ORANGE : WHITE); }
        if (t % 200) continue;
        dog(); u32 k = keys(), fresh = k & ~was;
        if (k != was && k) { nl(); s("Key "); for (u32 i = 0; i < 20; i++) if (k >> i & 1) { s(name[i]); s(" "); } say(); show(84, WHITE); }
        was = k; lamp(k >> 1 & 1);
        if (fresh & BIT(12)) ch = (ch + 1) % 7, station();
        if (fresh & BIT(8)) ch = (ch + 6) % 7, station();
        if (fresh & BIT(6)) loud = !loud, sound(loud);
        if (fresh & (BIT(16) | BIT(5))) { nl(); s(fresh & BIT(16) ? "HEARD CLEARLY: " : "NOT HEARD: "); mhz(wx[ch]); s(away ? ", plug out" : ", plug in"); s(loud ? ", sound on" : ", sound off"); say(); show(94, GREEN); }
        if (turned != shown) { shown = turned; nl(); s("Knob "); sign(shown); say(); show(94, WHITE); }
        if (t % 1000 == 0) {
            u32 r = strength(), w = r > 60 ? (r - 60) * 2 / 3 : 0; if (w > 156) w = 156;
            box(2, 66, 156, 6, 0x2104); if (w) box(2, 66, w, 6, GREEN);
            nl(); s("Signal "); dec(r); s(" noise "); dec(radioread(0x65) & 0x7f); show(74, WHITE);
        }
        if (t % 80000 == 0) { nl(); mhz(wx[ch]); s(" signal "); dec(strength()); s(" noise "); dec(radioread(0x65) & 0x7f); s(" battery "); dec(volt(6)); s(loud ? " sound on" : " sound off"); say(); }
    }
}
