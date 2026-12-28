# RT-900 BT: what is known about the hardware

Found on December 27 and 28, 2026, by studying the maker's firmware V1.20P (board H1.1B) and its update program, and by running the parts that do
an update on a computer. Facts for writing own firmware; none of the maker's code or files is here.

**On a real radio** only one thing was tried so far: reading and writing the channels and settings with KITSUNE CPS 2.72. It works. Nothing was
measured on a board.

## Chips

| Part | Finding | How sure |
|---|---|---|
| Processor | JieLi AC695X, family BR23, instruction set pi32v2, with 1 MB of flash memory | Named in the firmware file. The size follows from the layout below |
| Radio chip | BK4819 family | Register values match the BK4819 driver Radtel published for the RT-900 without Bluetooth |
| Screen | ST7735 type | Its commands (2A, 2B, 2C, 11, 29, 36, 3A, B1, E0) are sent to it |
| Memory chip | SPI flash on the same bus as the screen. Channels, settings and calibration are in it | Read (03) and block erase (52) with a 24-bit address are sent to it |
| FM broadcast | Probably the receiver inside the processor. RDS: not known | Only names of tasks (fm_inside) |

## Pins

The program asks for a pin by its number and then changes one bit. Number and bit agreed in 191 of 202 places.

| Pin | Job | How sure |
|---|---|---|
| PC0, PC1, PA10 | Radio chip: select, clock, data, by software | Sure |
| PB10, PB8 | Screen: select; low for a command, high for data | Sure |
| PB4 | Memory chip: select | Sure |
| PC2 to PC5 | Keypad: the lines that are driven | Sure |
| PA6 to PA9 | Keypad: the lines that are read, low when pressed. PA7 and PA8 low without the matrix: the two side keys at switch-on | Sure |
| PA12 | PTT, low when pressed | Sure: with it, keys at switch-on choose the hidden modes |
| USB D− and D+ (numbers 62 and 61) | The programming cable: the radio sends on D− and receives on D+ | Sure for updates |
| PB7 | Screen light | Sure: follows the light setting |
| PB6 | Power switch, high when it is turned off | Likely |
| PB11 | Holds the power on; low switches the radio off | Likely |
| PB5 | Receive lamp: on while a signal opens the squelch | Likely |
| PR1 | Speaker amplifier | Likely |
| PR0 | An output, perhaps the transmit lamp | Open |
| PC7, PA3, PA4 | Used, purpose open | Open |

Transmit power goes through the radio chip (register 36), as in Radtel's published source. Its outputs also switch the receive and transmit
paths of the bands there; not compared for this radio yet. Open: microphone path, battery voltage, which SPI unit is used.

## The flash memory in the processor

| From | What |
|---|---|
| 0x00000 | Head: a list of what is in the flash |
| 0x000A0 | Start program, 8,168 bytes. It runs at 0x4000 |
| 0x02088 | Its settings |
| 0x03000 | List of the program area, then from 0x3100 the radio program (465,716 bytes in V1.20P). The area ends at 0x95000 |
| 0xCF000 | VM, 0x1C000 bytes: data of the Bluetooth part. An update puts its loader at 0xE6000 |
| 0xEC000 | BTIF, 0x1000 bytes |
| 0xED000 | USER, 0x8000 bytes |
| 0xF5000 | USERLOGO, 0xA000 bytes |
| 0xFF000 | The chip's key |

An update changes 0x3000 to 0x95000, VM and BTIF. It doesn't write to the start program, USER, USERLOGO, the key or the memory chip. What the Bluetooth part has in
VM is copied to its end first, and then the first 4 KB of VM are erased. Whether the radio finds that copy again wasn't looked into: Bluetooth devices may have to be
paired again.

## The update file (.anc)

It is a JieLi UFW container under a mask of Radtel's.

- **The mask** is in blocks of 1024 bytes, except the first two and last two: block number modulo 3 is 0: none, 1: `KDHT`, 2: `RBGI`. A byte is
  combined (XOR) with the letter at its place, unless it is 00, FF, the letter or its complement
- **JieLi's scrambling** is a running key of 16 bits. Each byte is combined with its low byte. Then the key moves one bit to the left, and is
  combined with 1021 if a 1 fell out
- **All checksums** are CRC-16: polynomial 1021, start 0. Numbers have the low byte first
- **Head:** 64 bytes, scrambled with FFFF. Checksum of what follows, at 4 the length of the file, at 8 the number of parts, at 16 `AC695X`
- **List of parts:** 80 bytes each, scrambled with FFFF from the start again. Checksum of what follows, at 4 the checksum of the part, at 8 its place, at
  12 its length, at 64 its name
- **`flash.bin`, `flash2.bin` to `flash6.bin`:** the whole firmware, six times, for flash chips that are divided in different ways. The loader takes the one that fits.
  The head of the flash is scrambled with FFFF, the program area with the chip's key C70F, combined with a quarter of the address. Both start again every 32 bytes
- **`ota.bin`:** ten loaders for the different ways to update. The one for the cable is `uart_user.bin`, 19,062 bytes, packed with LZ4; 21,768 bytes unpacked
- The checksums stored for `isd_config.ini`, `script.ver` and `blimit.bin` don't match what is in them. The loader doesn't look at them

## Update mode

1. Hold both side keys under PTT, the orange one and the one below it, and switch the radio on. The screen shows UPDATE…, and stays like that until the end
2. Then the plug goes in: 9600 baud, 8N1
3. The **radio program** waits for a call from the computer, fetches the loader for the cable (25 seconds), puts it into VM, leaves a note for the start
   program, and restarts
4. The **start program** finds the note and starts the loader
5. The **loader** calls the computer at 9600 baud, takes the speed it is told, compares the whole program with the file and fetches only what is different. Then
   it removes the note, fills BTIF from 0xEC200 on with zeros, and restarts. If nothing is different, it writes nothing to the program area

At 57600 baud a completely different version takes about two minutes.

### Messages

`AA 55`, length (2 bytes), content, checksum over everything before it. The radio asks and the computer answers. The first byte of the content says what it is:

| Byte | From | Meaning |
|---|---|---|
| `01` | Both | A call, and the speed (4 bytes). The radio calls with 01. If the computer names another speed than now, the radio changes to it and calls again. If it names the same, the radio begins |
| `02` | Both | The radio asks for a piece of the file: place (4), length (4). The answer repeats both and adds the data, from the file without its mask |
| `03` | Both | The end, with an error number; 0 is good. The loader wants 03 back |
| `04` | Both | From the loader: how many bytes it will fetch (4). It wants 04 back |
| `05` | Both | Still there |
| `06` | Computer | Wakes the update mode of the radio program. The loader doesn't need it: it calls by itself, about once a second |

JieLi's SDK has the source of the radio program's part under the Apache License 2.0, in `apps/common/update/uart_update.c`, with the same numbers. So own firmware can
have this update mode without anything of Radtel's.

### The note for the start program

112 bytes, 256 bytes before the end of a 4 KB block (0xEAF00 in V1.20P), and also in the memory, which lasts through a restart. It is `UPDATA_PARM` in
`include_lib/update/update.h` of the SDK: checksum of bytes 2 to 79, 5A04 for the cable, 5A01 for ready, 5441, at 40 the two pins and the speed, at 72 the place of the loader.

### If it breaks off

The start program looks at the note in the memory first. Without one it checks the list of the program area at 0x3000. If that is in order, it starts the radio program. If
not, it searches the end of every 4 KB block for the note and starts the loader, as often as the radio is switched on.

The loader erases the block at 0x3000 first, writes from the end to the start, and writes that list last. So:

- Before it begins to erase, the old firmware still starts
- From then on, the radio starts the loader, and the update can be repeated until it works. The screen stays empty
- **One moment isn't covered:** the last 512 bytes are written as two pages, 0x3000 and then 0x3100. If the power fails between the two, about a thousandth of a second, the list is in order
  but the start of the program is missing. The cable can't repair that. A pulled plug can't cause it, because both pages are already in the radio by then

### Error numbers of the loader

| Number | Meaning |
|---|---|
| 1 | Locked with another key |
| 0x81 | Length of the file |
| 0x82, 0x83 | Length and checksum of the loader |
| 0x84, 0x85 | Head of the file, head of the flash |
| 0x86 | No image that fits this chip |
| 0x87 | The computer didn't send what was asked for |
| 0x88 | What was written reads back differently |
| 0x89, 0x8A | The start program or the product doesn't fit |
| 0x8D | A block couldn't be erased |
| 0x92 | Not enough memory |

### How this was checked

The start program, the update mode and the loader were run on a computer, instruction by instruction, with a simulated flash chip and serial line, against KITSUNE CPS itself.
An update to another version, the same version again, a cable with faults, a plug pulled out in the middle, and the power cut off at 76 different moments: in the end the
right firmware was in the flash every time. This can't show a wrong idea about the hardware, and it isn't a try on a real radio. The simulation needs the maker's files, so it isn't here.

## Tools

- Compiler for Linux: https://pkgman.jieliapp.com/s/linux-toolchain, unpacked as `/opt/jieli`. It has a disassembler too
- Packing tools for Linux: https://pkgman.jieliapp.com/s/linux-postbuild, unpacked as `/opt/utils`
- Both lead to files on `jl-update.oss-cn-shenzhen.aliyuncs.com`. Don't put them in this repository: no license to share them was found
- Chip SDK with drivers and Bluetooth: https://github.com/Jieli-Tech/fw-AC63_BT_SDK (Apache License 2.0). Its example `ac635n_spp_and_le` was
  compiled and linked with these tools; packing it wasn't tried
- Reading the maker's files: https://github.com/kagaimiq/jl-misctools and https://github.com/kagaimiq/jielie

## Before anything goes on a radio

1. KITSUNE CPS can put the maker's V1.20P back from a Mac. Built, in 2.88. **To do: try it on the real radio**
2. The way back for a radio that doesn't start is understood: above. It works as long as the start program stays and the update wasn't finished
3. A finished update with a firmware that hangs is another matter: then only that firmware's own update mode helps. So the first own firmware looks at the two side keys
   before anything else and has this update mode, does as little as possible besides, and never transmits. It keeps the maker's start program
