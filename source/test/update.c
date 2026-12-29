// MIKA's update mode for the RT-900 BT. It does what the maker's does (docs/hardware.md, Update mode): it fetches the loader out of an update file on the computer, puts it
// beside the firmware, leaves the note for the start program and restarts. The firmware itself isn't touched here, the loader does that.
// It runs from the memory. The commands are those of JieLi's SDK, apps/common/update/uart_update.c (Apache License 2.0)
#include "board.h"
#define AT 0xe6000u        // the end of the area VM: the loader, and the note 256 bytes before the end of its last block
#define END 0xeb000u
#define NOTEAT 0xeaf00u
#define BL 4096u
u32 flashid;
// --- the flash memory in the processor, on SPI0. Its select line is PA13 or PD3, depending on how the chip was built
static void sel(u32 on)
{
    if (IOMAP0 >> 16 & 1) { if (on) PORTA->OUT &= ~BIT(13); else PORTA->OUT |= BIT(13); PORTA->DIR &= ~BIT(13); }
    else { if (on) PORTD->OUT &= ~BIT(3); else PORTD->OUT |= BIT(3); PORTD->DIR &= ~BIT(3); }
    for (volatile u32 i = 0; i < 10; i++);
}
static void ready(u32 n) { while (n-- && !(SPI0->CON & BIT(15))); SPI0->CON |= BIT(14); }
static void put(u8 b) { SPI0->CON &= ~BIT(12); SPI0->BUF = b; ready(4000); }
static u8 take(void) { SPI0->CON |= BIT(12); SPI0->BUF = 0xff; ready(4000); return SPI0->BUF; }
static void place(u8 c, u32 a) { put(c); put(a >> 16); put(a >> 8); put(a); }
static void on(u32 again)   // as the maker's loader does it: descrambler and direct running off, one data line
{
    if (again) {                                        // its power comes from PD4: switch it on softly, as the loader does
        PORTD->PD &= ~BIT(4); PORTD->PU |= BIT(4); PORTD->DIR |= BIT(4); PORTD->HD &= ~BIT(4); PORTD->HD0 &= ~BIT(4); PORTD->OUT |= BIT(4); PORTD->DIR &= ~BIT(4);
        waitus(20); PORTD->HD |= BIT(4); PORTD->HD0 |= BIT(4); waitms(20);
    }
    DSP_CON &= ~BIT(8); SFC_CON = 0; ENC_CON = 0; SPI0->CON = 0x38; IOMAP1 &= ~BIT(1); SPI0->BAUD = 2;
    PORTD->DIR &= ~3u; if (IOMAP0 >> 16 & 1) PORTA->DIR |= BIT(14); else PORTD->DIR |= BIT(2);
    SPI0->CON |= BIT(0); sel(0);
    sel(1); for (u32 i = 0; i < 4; i++) put(0xff); sel(0); sel(1); place(0xab, 0xffffff); sel(0); waitus(50);     // out of the fast reading of the start program, and awake
}
static void fl_read(void *to, u32 a, u32 n) { u8 *p = to; sel(1); place(3, a); while (n--) *p++ = take(); sel(0); }
static u32 busy(void) { sel(1); put(5); u32 v = take(); sel(0); return v & 1; }
static void settle(u32 ms) { for (ms *= 10; ms && busy(); ms--) waitus(100), dog(); }
static u32 mine(u32 a, u32 n) { return a >= AT && a + n <= END; }          // nothing outside of this is ever written
static void erase(u32 a) { if (!mine(a, BL) || a % BL) return; sel(1); put(6); sel(0); sel(1); place(0x20, a); sel(0); settle(1000); }
static void write(const u8 *p, u32 a, u32 n)
{
    while (n && mine(a, n)) {
        u32 k = 256 - a % 256; if (k > n) k = n;
        sel(1); put(6); sel(0); sel(1); place(2, a); for (u32 i = 0; i < k; i++) put(p[i]); sel(0); settle(20); p += k; a += k; n -= k;
    }
}
// --- helpers
static u32 l16(const u8 *p) { return p[0] | p[1] << 8; }
static u32 l32(const u8 *p) { return l16(p) | l16(p + 2) << 16; }
static void s32(u8 *p, u32 v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
static u32 same(const void *a, const void *b, u32 n) { const u8 *p = a, *q = b; while (n--) if (*p++ != *q++) return 0; return 1; }
static void copy(void *a, const void *b, u32 n) { u8 *p = a; const u8 *q = b; while (n--) *p++ = *q++; }
static void clear(u8 *p, u32 n) { u32 k = 0xffff; while (n--) { *p++ ^= k; k = (k << 1 ^ (k & 0x8000 ? 0x1021 : 0)) & 0xffff; } }     // JieLi's scrambling
static u32 piece(u8 *to, u32 a, u32 n)   // a piece of the file on the computer, up to 512 bytes
{
    u32 off = 0; u8 q[9]; q[0] = 2; s32(q + 1, a); s32(q + 5, n);
    for (u32 t = 0; t < 5; t++) {
        packet(q, 9);
        for (u32 i = 0; i < 25000; i++) { u32 l; const u8 *p = hear(&l); if (p && l == n + 9 && same(p, q, 9)) { copy(to, p + 9, n); return 1; } waitus(100); if (i % 100 == 0) dog(), off = PORTB->IN & BIT(6) ? off + 1 : 0; if (off > 5) goodbye(); }
    }
    return 0;
}
static u8 ld[END - AT], blk[BL];
static void head(u8 *e, u32 n)   // the entry in front of it
{
    for (u32 i = 0; i < 32; i++) e[i] = 0;
    e[2] = e[3] = 0xff; s32(e + 4, AT); s32(e + 8, n + 32); e[12] = 0x41; e[13] = e[14] = e[15] = 0xff; copy(e + 16, "LOADER.BIN", 10); u32 c = crc(e + 2, 30); e[0] = c; e[1] = c >> 8;
}
u32 update(const char *text)   // comes back only if something is wrong. text: up to 31 letters, they are in the note
{
    u8 e[80]; u32 at = 0, n = 0, sum = 0;
    for (u32 t = 0;; t++) {                             // is the flash memory read as it should be?
        if (t == 2) return UP_FLASH;
        on(t); sel(1); put(0x9f); flashid = take() << 16; flashid |= take() << 8; flashid |= take(); sel(0); flashid |= t << 24;
        fl_read(e, 0, 32); clear(e, 32); if (crc(e + 2, 30) == l16(e)) break;
    }
    if (!piece(e, 0, 64)) return UP_FILE;
    clear(e, 64); u32 parts = l16(e + 8); if (crc(e + 2, 62) != l16(e) || !same(e + 16, "AC695X", 7) || parts > 40) return UP_FILE;
    for (u32 i = 0; i < parts && !at; i++) { if (!piece(e, 64 + 80 * i, 80)) return UP_FILE; clear(e, 80); if (crc(e + 2, 78) != l16(e)) return UP_FILE; if (same(e + 64, "ota.bin", 8)) at = l32(e + 8); }
    if (!at) return UP_FILE;
    for (u32 i = 0; i < 16 && !n; i++) { if (!piece(e, at + 32 * i, 32) || crc(e + 2, 30) != l16(e)) return UP_FILE; if (same(e + 16, "uart_user.bin", 14)) at += l32(e + 4), n = l32(e + 8), sum = l16(e + 2); }
    if (!n || n > NOTEAT - AT - 32) return UP_LOADER;
    for (u32 i = 0; i < n; i += 512) if (!piece(ld + 32 + i, at + i, n - i < 512 ? n - i : 512)) return UP_LOADER;
    if (crc(ld + 32, n) != sum) return UP_LOADER;
    head(ld, n); n += 32;
    // The last block also has what the maker's update mode saved from the Bluetooth part. It stays
    u8 *m = blk + NOTEAT % BL; u32 last = END - BL; fl_read(blk, last, BL);
    for (u32 i = last - AT; i < n; i++) blk[i - (last - AT)] = ld[i];
    for (u32 i = 0; i < 256; i++) m[i] = i < 112 ? 0 : 0xff;
    m[2] = 4; m[3] = 0x5a; m[4] = 1; m[5] = 0x5a; m[6] = 0x41; m[7] = 0x54;                    // for the cable, ready
    for (u32 i = 0; i < 31 && text[i]; i++) m[8 + i] = text[i];
    s32(m + 40, 61); s32(m + 44, 62); s32(m + 48, 9600); s32(m + 72, AT); u32 c = crc(m + 2, 78); m[0] = c; m[1] = c >> 8;
    for (u32 a = AT; a < last && a < AT + n; a += BL) { u32 k = AT + n - a; erase(a); write(ld + (a - AT), a, k < BL ? k : BL); }
    erase(last); write(blk, last, BL);
    for (u32 a = 0; a < n && a < last - AT; a += 64) { fl_read(e, AT + a, 64); if (!same(e, ld + a, n - a < 64 ? n - a : 64)) return UP_VERIFY; }
    for (u32 a = 0; a < BL; a += 64) { fl_read(e, last + a, 64); if (!same(e, blk + a, 64)) return UP_VERIFY; }
    NOTE[0] = NOTE[1] = 0; copy((void *)(NOTE + 2), m, 112); sync();
    restart(); return UP_WRITE;
}
