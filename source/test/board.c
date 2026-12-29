// The RT-900 BT, as far as it is known: docs/hardware.md. Nothing here waits forever, nothing here can transmit
#include "board.h"
void waitus(u32 us)   // up to 21 ms
{
    TIMER3->CON = BIT(14); TIMER3->CNT = 0; IOMAP1 |= BIT(27); TIMER3->PRD = us * 3; TIMER3->CON = 0x15;
    for (u32 n = us * 48 + 200; n && !(TIMER3->CON & BIT(15)); n--);
    TIMER3->CON = BIT(14);
}
void waitms(u32 ms) { while (ms--) waitus(1000), knob(); }
static u8 p33(u8 b) { P33_DAT = b; P33_CON |= BIT(4); for (u32 n = 1000; n && (P33_CON & BIT(1)); n--); return P33_DAT; }
static u8 p33reg(u32 how, u32 reg, u8 v)
{
    if (reg & 0x8000) P33_CON |= BIT(8) | BIT(0); else P33_CON &= ~BIT(8), P33_CON |= BIT(0);
    p33(how | (reg >> 8 & 3)); p33(reg); v = p33(v); P33_CON &= ~0x101u; return v;
}
u32 power(u32 reg) { return p33reg(0x80, reg, 0x5e); }          // registers of the power part: read, set bits, clear bits
void poweron(u32 reg, u8 bits) { p33reg(0x20, reg, bits); }
void poweroff(u32 reg, u8 bits) { p33reg(0x40, reg, ~bits); }
void dog(void) { poweron(0x80, BIT(6)); }                       // the watchdog starts from the beginning again: 4 seconds
void restart(void) { poweron(0xa0, BIT(4)); for (;;); }         // and if that doesn't do it, the watchdog does
static void out(PORT *p, u32 pin, u32 v) { u32 b = BIT(pin); if (v) p->OUT |= b; else p->OUT &= ~b; p->PU &= ~b; p->PD &= ~b; p->DIE |= b; p->DIR &= ~b; }
static void in(PORT *p, u32 pin) { u32 b = BIT(pin); p->PD &= ~b; p->PU |= b; p->DIE |= b; p->DIR |= b; }
void board(void)
{
    // PB11 holds the power on. The pins keep their settings through a restart, so it is on already: goodbye() lets it go
    out(PORTB, 4, 1); out(PORTB, 10, 1); out(PORTB, 9, 1); out(PORTB, 8, 1);    // memory chip and screen not selected, screen not in reset
    out(PORTB, 0, 0); out(PORTB, 1, 0); in(PORTB, 2);            // SPI1: clock, data out, data in
    IOMAP1 &= ~BIT(4); SPI1->CON = BIT(14); SPI1->CON |= BIT(3) | BIT(4) | BIT(5) | BIT(7); SPI1->BAUD = 4; SPI1->CON |= BIT(0);
    out(PORTC, 0, 1); out(PORTC, 1, 0); out(PORTA, 10, 0);       // radio chip: not selected
    for (u32 i = 2; i < 6; i++) out(PORTC, i, 1);          // keypad
    for (u32 i = 6; i < 10; i++) in(PORTA, i);
    in(PORTA, 12); in(PORTA, 3); in(PORTA, 4); in(PORTB, 6);        // PTT, knob, power switch
    out(PORTB, 5, 0); out(PORTB, 7, 1);                       // lamp off, light on
}
void goodbye(void)   // the knob was turned to off
{
    speaker(0); light(0); lamp(0); PORTB->OUT &= ~BIT(11); PORTB->DIE |= BIT(11); PORTB->DIR &= ~BIT(11);
    for (u32 i = 0; i < 30; i++) waitms(100), dog();
    restart();                                          // still here? Then with Radtel's firmware
}
void speaker(u32 on) { if (on) poweron(0x8099, BIT(1)); else poweroff(0x8099, BIT(1)); poweroff(0x809a, BIT(1)); }     // PR1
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
    window(x, y, w, h); for (u32 i = 0; i < h; i++) spiout(px, 2 * w), knob(); done();
}
extern const u8 font[64][5];
u32 text(u32 x, u32 y, const char *s, u16 c, u16 back, u32 k)   // k: 1 small, 2 large
{
    for (; *s && x + 6 * k <= 160; s++, x += 6 * k) {
        u8 ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch < 32 || ch > 95) ch = '?';
        u8 *p = px; const u8 *f = font[ch - 32];
        for (u32 r = 0; r < 8 * k; r++) for (u32 q = 0; q < 6 * k; q++) { u16 v = q / k < 5 && f[q / k] >> (r / k) & 1 ? c : back; *p++ = v >> 8; *p++ = v; }
        knob(); window(x, y, 6 * k, 8 * k); spiout(px, 96 * k * k); done(); knob();
    }
    return x;
}
u32 memoryid(void) { PORTB->OUT &= ~BIT(4); spi(0x9f); u32 v = spi(0) << 16; v |= spi(0) << 8; v |= spi(0); PORTB->OUT |= BIT(4); return v; }

// --- the radio chip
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

// Writing, for receiving only. What could transmit is refused here, whatever a program asks for: in 30 the bits 1 to 3 (transmit part, amplifier),
// in 33 the switches 04 and 08 (supply of the two power stages). 36, the power, isn't on the list at all, nor are 40, 50 and 7D, which only shape what is transmitted
static const u8 allowed[] = { 0x00, 0x10, 0x11, 0x12, 0x13, 0x14, 0x19, 0x1c, 0x1d, 0x1e, 0x1f, 0x25, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2f, 0x30, 0x31, 0x33, 0x37, 0x38, 0x39, 0x3a, 0x3e, 0x42, 0x43,
    0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4d, 0x4e, 0x4f, 0x53, 0x74, 0x77, 0x7b, 0x7e };
u32 radiowrite(u32 reg, u32 v)
{
    u32 i = 0; while (i < sizeof allowed && allowed[i] != reg) i++;
    if (i == sizeof allowed || (reg == 0x30 && v & 0x000e) || (reg == 0x33 && v & 0x000c) || (reg == 0x31 && v)) return 0;
    u32 a = reg << 16 | (v & 0xffff); CLK(0); PORTC->OUT &= ~BIT(0); waitus(2);
    for (i = 0; i < 24; i++, a <<= 1) { CLK(0); if (a & 0x800000) PORTA->OUT |= BIT(10); else PORTA->OUT &= ~BIT(10); waitus(2); CLK(1); }
    CLK(0); PORTC->OUT |= BIT(0); PORTA->OUT &= ~BIT(10); waitus(2); return 1;
}
// After switching on, the radio chip knows nothing: the update mode doesn't set it up. These are the settings this model receives with
static const u16 setup[][2] = {
    { 0x37, 0x9d1f }, { 0x10, 0x0318 }, { 0x11, 0x033a }, { 0x12, 0x03db }, { 0x13, 0x03df }, { 0x14, 0x0210 }, { 0x49, 0x2ab2 }, { 0x7b, 0x73dc },         // power, automatic gain
    { 0x1c, 0x07c0 }, { 0x1d, 0xe555 }, { 0x1e, 0x4c58 }, { 0x1f, 0x865a }, { 0x3e, 0x94c6 }, { 0x25, 0xc1ba }, { 0x3a, 0x9a7c }, { 0x19, 0x1041 },
    { 0x28, 0x0b40 }, { 0x29, 0xaa00 }, { 0x2c, 0x0022 }, { 0x2f, 0x9890 }, { 0x53, 0x2028 }, { 0x46, 0x6050 }, { 0x4a, 0x5430 },
    { 0x4d, 0xa004 }, { 0x4e, 0x3815 }, { 0x4f, 0x3f3b }, { 0x77, 0xccef }, { 0x7e, 0x303e }, { 0x74, 0xe61c }, { 0x44, 0x91c1 }, { 0x45, 0x3040 },
    { 0x31, 0 }, { 0x42, 0x6b5a }, { 0x2a, 0x7400 }, { 0x2b, 0 }, { 0x47, 0x6042 }, { 0x48, 0xb30f }, { 0x37, 0x9f1f },                                   // FM, sound off
};
u32 radiosetup(void)   // how many settings read back differently
{
    u32 bad = 0; radiowrite(0, 0x8000); waitms(2); radiowrite(0, 0); waitms(2);
    for (u32 i = 0; i < sizeof setup / 4; i++) radiowrite(setup[i][0], setup[i][1]);
    for (u32 i = 1; i < sizeof setup / 4; i++) bad += radioread(setup[i][0]) != setup[i][1];
    return bad;
}
void tune(u32 f)   // in steps of 10 Hz
{
    u32 v = radioread(0x33) & ~0x3e3eu;                 // all five switches connected and off, then the one for this band
    radiowrite(0x33, v | (f >= 30000000 ? 0x20 : 0x10)); radiowrite(0x43, 0x3028);
    radiowrite(0x38, f & 0xffff); radiowrite(0x39, f >> 16); radiowrite(0x30, 0); radiowrite(0x30, 0x0200); radiowrite(0x30, 0xbff1);
}
void sound(u32 on) { radiowrite(0x47, on ? 0x6142 : 0x6042); radiowrite(0x48, 0xb30f); speaker(on); }      // with the plug in, the radio's own speaker is off: the socket does that

// --- the knob for channels: PA3 and PA4 are high at rest and go low one after the other. Looked at while waiting and drawing too, or quick clicks are lost
int turned;                                             // clicks, to the right is more
void knob(void)
{
    static u8 was = 3; static signed char sum; static const signed char way[16] = { 0, 1, -1, 0, -1, 0, 0, 1, 1, 0, 0, -1, 0, -1, 1, 0 };
    u32 q = PORTA->IN >> 3 & 3; if (q == was) return;
    sum += way[was << 2 | q]; was = q;
    if (q == 3) { if (sum >= 2) turned++; if (sum <= -2) turned--; sum = 0; }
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
static u8 pk[88] __attribute__((aligned(4))), got[536]; static u32 rn;
void cable(void)
{
    CLK_CON1 &= ~0xc00u;                                // its clock: 48 MHz
    UART1->CON0 = 0x3400; UART1->CON1 = 0; UART1->BAUD = 48000000 / 9600 / 4 - 1;
    USB_CON0 = 0; USB_IO = 0xf58; IOMAP3 = (IOMAP3 & ~0xf000f0u) | 0x100040; IOMAP2 = (IOMAP2 & ~0x3fu) | 62;
    UART1->CON0 = 0x3401;
}
u32 crc(const u8 *p, u32 n) { u32 c = 0; while (n--) { c ^= *p++ << 8; for (u32 i = 0; i < 8; i++) c = c & 0x8000 ? c << 1 ^ 0x1021 : c << 1; c &= 0xffff; } return c; }
void packet(const u8 *p, u32 n)   // n up to 80
{
    for (u32 i = 0; i < n; i++) pk[4 + i] = p[i];
    pk[0] = 0xaa; pk[1] = 0x55; pk[2] = n; pk[3] = 0; u32 c = crc(pk, n + 4); pk[n + 4] = c; pk[n + 5] = c >> 8;
    UART1->CON0 |= BIT(13); UART1->TXADR = (u32)pk; UART1->TXCNT = n + 6; sync();
    for (u32 t = (n + 6) * 11 + 20; t && !(UART1->CON0 & BIT(15)); t--) waitus(100), dog(), knob();
    UART1->CON0 |= BIT(13);
}
void send(const char *s) { u8 p[80]; u32 n = 0; p[0] = 'M'; while (s[n] && n < 76) p[1 + n] = s[n], n++; packet(p, n + 1); }   // a line of text
const u8 *hear(u32 *n)   // a whole packet from the computer, or 0. To be called at least once a millisecond
{
    while (UART1->CON0 & BIT(14)) {
        u8 b = UART1->BUF; UART1->CON0 |= BIT(12); sync();
        if (rn == 0 && b != 0xaa) continue;
        if (rn == 1 && b != 0x55) { rn = b == 0xaa; continue; }
        got[rn++] = b; if (rn < 4) continue;
        u32 l = got[2] | got[3] << 8; if (!l || l > sizeof got - 6) { rn = 0; continue; }
        if (rn == l + 6) { rn = 0; if (crc(got, l + 4) == (got[l + 4] | got[l + 5] << 8)) { *n = l; return got + 4; } }
    }
    return 0;
}
