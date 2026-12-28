// The RT-900 BT, as far as it is known: docs/hardware.md. Nothing here waits forever, nothing here can transmit
#include "board.h"
void waitus(u32 us)   // up to 21 ms
{
    TIMER3->CON = BIT(14); TIMER3->CNT = 0; IOMAP1 |= BIT(27); TIMER3->PRD = us * 3; TIMER3->CON = 0x15;
    for (u32 n = us * 48 + 200; n && !(TIMER3->CON & BIT(15)); n--);
    TIMER3->CON = BIT(14);
}
void waitms(u32 ms) { while (ms--) waitus(1000); }
static void p33(u8 b) { P33_DAT = b; P33_CON |= BIT(4); for (u32 n = 1000; n && (P33_CON & BIT(1)); n--); }
u32 power(u32 reg) { P33_CON &= ~BIT(8); P33_CON |= BIT(0); p33(0x80 | (reg >> 8 & 3)); p33(reg); p33(0x5e); u32 v = P33_DAT & 255; P33_CON &= ~0x101u; return v; }   // a register of the power part
void dog(void) { P33_CON &= ~BIT(8); P33_CON |= BIT(0); p33(0x20); p33(0x80); p33(0x40); P33_CON &= ~0x101u; }   // the watchdog starts from the beginning again
static void out(PORT *p, u32 pin, u32 v) { u32 b = BIT(pin); if (v) p->OUT |= b; else p->OUT &= ~b; p->PU &= ~b; p->PD &= ~b; p->DIE |= b; p->DIR &= ~b; }
static void in(PORT *p, u32 pin) { u32 b = BIT(pin); p->PD &= ~b; p->PU |= b; p->DIE |= b; p->DIR |= b; }
void board(void)
{
    // PB11, which can hold the power on, stays as it is: so the knob always switches the radio off, whatever a program does
    out(PORTB, 4, 1); out(PORTB, 10, 1); out(PORTB, 9, 1); out(PORTB, 8, 1);    // memory chip and screen not selected, screen not in reset
    out(PORTB, 0, 0); out(PORTB, 1, 0); in(PORTB, 2);            // SPI1: clock, data out, data in
    IOMAP1 &= ~BIT(4); SPI1->CON = BIT(14); SPI1->CON |= BIT(3) | BIT(4) | BIT(5) | BIT(7); SPI1->BAUD = 4; SPI1->CON |= BIT(0);
    out(PORTC, 0, 1); out(PORTC, 1, 0); out(PORTA, 10, 0);       // radio chip: not selected
    for (u32 i = 2; i < 6; i++) out(PORTC, i, 1);          // keypad
    for (u32 i = 6; i < 10; i++) in(PORTA, i);
    in(PORTA, 12); in(PORTA, 3); in(PORTA, 4); in(PORTB, 6);        // PTT, knob, power switch
    out(PORTB, 5, 0); out(PORTB, 7, 1);                       // lamp off, light on
}
void lamp(u32 on) { if (on) PORTB->OUT |= BIT(5); else PORTB->OUT &= ~BIT(5); }
void light(u32 on) { if (on) PORTB->OUT |= BIT(7); else PORTB->OUT &= ~BIT(7); }

// --- SPI1: the screen and the memory chip
static void spiwait(u32 n) { while (n-- && !(SPI1->CON & BIT(15))); SPI1->CON |= BIT(14); }
static u8 spi(u8 b) { SPI1->CON &= ~BIT(12); SPI1->BUF = b; sync(); spiwait(2000); return SPI1->BUF; }
static void spiout(const void *b, u32 n) { SPI1->CON &= ~BIT(12); SPI1->ADR = (u32)b; SPI1->CNT = n; sync(); spiwait(n * 60 + 2000); }
static void command(u8 c) { PORTB->OUT &= ~(BIT(10) | BIT(8)); spi(c); PORTB->OUT |= BIT(8); }
static void data(u8 d) { spi(d); }
static void done(void) { PORTB->OUT |= BIT(10); }
void screen(void)
{
    command(0x11); done(); waitms(10);
    command(0x3a); data(5); done(); command(0x36); data(0x60); done(); command(0x29); done();
}
static void window(u32 x, u32 y, u32 w, u32 h)
{
    command(0x2a); data(0); data(x); data(0); data(x + w - 1); done();
    command(0x2b); data(0); data(y); data(0); data(y + h - 1); done();
    command(0x2c);
}
static u8 px[640] __attribute__((aligned(4)));
void box(u32 x, u32 y, u32 w, u32 h, u16 c)
{
    for (u32 i = 0; i < w; i++) px[2 * i] = c >> 8, px[2 * i + 1] = c;
    window(x, y, w, h); for (u32 i = 0; i < h; i++) spiout(px, 2 * w); done();
}
extern const u8 font[64][5];
u32 text(u32 x, u32 y, const char *s, u16 c, u16 back, u32 k)   // k: 1 small, 2 large
{
    for (; *s && x + 6 * k <= 160; s++, x += 6 * k) {
        u8 ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch < 32 || ch > 95) ch = '?';
        u8 *p = px; const u8 *f = font[ch - 32];
        for (u32 r = 0; r < 8 * k; r++) for (u32 q = 0; q < 6 * k; q++) { u16 v = q / k < 5 && f[q / k] >> (r / k) & 1 ? c : back; *p++ = v >> 8; *p++ = v; }
        window(x, y, 6 * k, 8 * k); spiout(px, 96 * k * k); done();
    }
    return x;
}
u32 memoryid(void) { PORTB->OUT &= ~BIT(4); spi(0x9f); u32 v = spi(0) << 16; v |= spi(0) << 8; v |= spi(0); PORTB->OUT |= BIT(4); return v; }

// --- the radio chip, only ever read
#define CLK(v) do { if (v) PORTC->OUT |= BIT(1); else PORTC->OUT &= ~BIT(1); waitus(2); } while (0)
u32 radioread(u32 reg)
{
    u32 v = 0, a = reg | 0x80;                          // 80: reading
    CLK(0); PORTC->OUT &= ~BIT(0); waitus(2);
    for (u32 i = 0; i < 8; i++, a <<= 1) { CLK(0); if (a & 0x80) PORTA->OUT |= BIT(10); else PORTA->OUT &= ~BIT(10); waitus(2); CLK(1); }
    CLK(0); PORTA->DIR |= BIT(10); waitus(2);
    for (u32 i = 0; i < 16; i++) { CLK(1); v = v << 1 | (PORTA->IN >> 10 & 1); CLK(0); }
    PORTA->DIR &= ~BIT(10); PORTC->OUT |= BIT(0); PORTA->OUT &= ~BIT(10); waitus(2);
    return v;
}

// --- keys. Returns one bit for each line and step: 0 to 3 without the matrix, then 4 for each of PC2 to PC5
u32 keys(void)
{
    u32 r = 0; PORTC->OUT |= 0x3c; waitus(20); r = ~PORTA->IN >> 6 & 15;
    for (u32 i = 0; i < 4; i++) { PORTC->OUT = (PORTC->OUT | 0x3c) & ~BIT(2 + i); waitus(20); r |= ((~PORTA->IN >> 6 & 15) & ~r) << (4 + 4 * i); }
    PORTC->OUT |= 0x3c; return r;
}

// --- voltages: channel 0 is PA1, 6 is PB3
u32 volt(u32 ch)
{
    u32 b = ch ? BIT(3) : BIT(1); PORT *p = ch ? PORTB : PORTA, *q = p; q->PU &= ~b; q->PD &= ~b; q->DIE &= ~b; q->DIR |= b; if (ch) q->DIEH &= ~b;
    ADC_CON = 0xf04e | ch << 8; ADC_CON |= BIT(4); ADC_CON |= BIT(6);
    for (u32 n = 40000; n && !(ADC_CON & BIT(7)); n--);
    u32 v = ADC_CON & BIT(7) ? ADC_RES : 0xffff; ADC_CON = BIT(6); ADC_CON = 0; return v;
}

// --- the programming cable: UART1 on the USB pins, 9600 baud. The radio sends on D+ and receives on D-
static u8 pk[88] __attribute__((aligned(4))); static u8 rx[40]; static u32 rn;
void cable(void)
{
    CLK_CON1 &= ~0xc00u;                                // its clock: 48 MHz
    UART1->CON0 = 0x3400; UART1->CON1 = 0; UART1->BAUD = 48000000 / 9600 / 4 - 1;
    USB_CON0 = 0; USB_IO = 0xf58; IOMAP3 = (IOMAP3 & ~0xf000f0u) | 0x100040; IOMAP2 = (IOMAP2 & ~0x3fu) | 62;
    UART1->CON0 = 0x3401;
}
static u32 crc(const u8 *p, u32 n) { u32 c = 0; while (n--) { c ^= *p++ << 8; for (u32 i = 0; i < 8; i++) c = c & 0x8000 ? c << 1 ^ 0x1021 : c << 1; c &= 0xffff; } return c; }
void send(const char *s)   // 'M' and a line of text, in a packet like those of the update
{
    u32 n = 0; while (s[n] && n < 76) pk[5 + n] = s[n], n++;
    pk[0] = 0xaa; pk[1] = 0x55; pk[2] = n + 1; pk[3] = 0; pk[4] = 'M'; u32 c = crc(pk, n + 5); pk[n + 5] = c; pk[n + 6] = c >> 8;
    UART1->CON0 |= BIT(13); UART1->TXADR = (u32)pk; UART1->TXCNT = n + 7; sync();
    for (u32 t = (n + 7) * 11 + 20; t && !(UART1->CON0 & BIT(15)); t--) waitus(100), dog();
    UART1->CON0 |= BIT(13);
}
u32 hear(void)   // a packet from the computer? Its second byte, or 0. The first one is 'M'
{
    while (UART1->CON0 & BIT(14)) {
        u8 b = UART1->BUF; UART1->CON0 |= BIT(12); sync();
        if (rn == 0 && b != 0xaa) continue; if (rn == 1 && b != 0x55) { rn = b == 0xaa; continue; }
        rx[rn++] = b; if (rn > 3 && (rx[3] || rx[2] > 30 || rx[2] < 2)) { rn = 0; continue; }
        if (rn > 4 && rn == rx[2] + 6u) { u32 n = rn; rn = 0; if (crc(rx, n - 2) == (rx[n - 2] | rx[n - 1] << 8) && rx[4] == 'M') return rx[5]; }
    }
    return 0;
}
