// The parts of the JieLi AC695X (BR23) that the test programs use. Names and places as in JieLi's published SDK (br23.h, Apache License 2.0)
#pragma once
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define REG(a) (*(volatile u32 *)(a))
#define BIT(n) (1u << (n))
typedef volatile struct { u32 OUT, IN, DIR, DIE, PU, PD, HD0, HD, DIEH; } PORT;
#define PORTA ((PORT *)0x1e5000)
#define PORTB ((PORT *)0x1e5040)
#define PORTC ((PORT *)0x1e5080)
#define PORTD ((PORT *)0x1e50c0)
typedef volatile struct { u32 CON, CNT, PRD, PWM; } TIMER;
#define TIMER3 ((TIMER *)0x1e0700)
typedef volatile struct { u32 CON, BAUD, BUF, ADR, CNT; } SPI;
#define SPI0 ((SPI *)0x1e1c00)
#define SPI1 ((SPI *)0x1e1d00)
typedef volatile struct { u32 CON0, CON1, BAUD, BUF, OTCNT, TXADR, TXCNT, RXSADR, RXEADR, RXCNT, HRXCNT; } UART;
#define UART1 ((UART *)0x1e2100)
#define ADC_CON REG(0x1e3100)
#define ADC_RES REG(0x1e3104)
#define P33_CON REG(0x1e3e08)
#define P33_DAT REG(0x1e3e0c)
#define CLK_CON1 REG(0x1e0010)
#define USB_CON0 REG(0x1e1800)
#define USB_IO REG(0x1e5100)
#define IOMAP0 REG(0x1e5118)
#define IOMAP1 REG(0x1e511c)
#define IOMAP2 REG(0x1e5120)
#define IOMAP3 REG(0x1e5124)
#define DSP_CON REG(0x101000)
#define SFC_CON REG(0x1f0200)      // the unit that runs programs out of the flash memory
#define ENC_CON REG(0x1e4100)      // its descrambler
#define NOTE ((volatile u32 *)0x2ff80)   // where the start program looks for a program to start
#define sync() __asm__ volatile("csync")
