# RT-900 BT: what is known about the hardware

Found on December 27 and 28, 2026, by studying the maker's firmware V1.20P (board H1.1B) and its update program, and by running the parts that do
an update on a computer. Facts for writing own firmware; none of the maker's code or files is here.

**On a real radio** these were tried on December 28, 2026, and work: reading and writing the channels and settings with KITSUNE CPS 2.72; the whole way of an update with the version the
radio already had, so nothing had to be written; and test 1, a program of our own from the memory, with screen, light, all keys, the radio chip, voltages and the cable in both directions.
Test 2 worked in part, see Test programs. **With the programming plug in, the radio's speaker is off**, so nothing can be heard then: that is how the owner found it.
Nothing was measured on a board.

## Chips

| Part | Finding | How sure |
|---|---|---|
| Processor | JieLi AC695X, family BR23, instruction set pi32v2, with 1 MB of flash memory | Named in the firmware file. The size follows from the layout below |
| Radio chip | BK4829, a successor of the BK4819 | Its register 0 says 4829, on a real radio. The registers are used like those of the BK4819 |
| Screen | ST7735 type, 160 x 128, 16 bits for each point | Its commands (2A, 2B, 2C, 11, 29, 36, 3A, B1, E0) are sent to it, with 36 = 60 and 3A = 05 |
| Memory chip | SPI flash on the same bus as the screen, 1 MB, answers 9F with EF 40 14. Channels, settings and calibration are in it | Read (03) and block erase (52) with a 24-bit address are sent to it |
| FM broadcast | Probably the receiver inside the processor. RDS: not known | Only names of tasks (fm_inside) |

## Pins

The program asks for a pin by its number and then changes one bit. Number and bit agreed in 191 of 202 places.

| Pin | Job | How sure |
|---|---|---|
| PC0, PC1, PA10 | Radio chip: select, clock, data, by software. 8 bits for the register (80 added for reading), then 16 bits | Sure |
| PB0, PB1, PB2 | The bus of screen and memory chip: clock, data out, data in. It is the processor's unit SPI1, port A | Sure |
| PB10, PB8, PB9 | Screen: select; low for a command, high for data; reset, low for a moment | Sure |
| PB4 | Memory chip: select | Sure |
| PC2 to PC5 | Keypad: the lines that are driven | Sure |
| PA6 to PA9 | Keypad: the lines that are read, low when pressed, with the processor's pull-ups. One key on each of them connects to ground, without the matrix: the two side keys are on PA7 and PA8 | Sure |
| PA12 | PTT, low when pressed. **The data of the cable pulls it low too**, for a moment with each byte: seen on a real radio. A firmware must wait until it stays low before it transmits, and never transmit while the computer talks | Sure |
| USB D+ and D− (numbers 61 and 62) | The programming cable, on the processor's unit UART1: the radio sends on D+ and receives on D− | Sure for updates |
| PB7 | Screen light, on when high | Sure: follows the light setting |
| PB6 | Power switch, high when it is turned off | Sure: the program saves and switches off then |
| PB11 | Holds the power on; low switches the radio off | Likely. It keeps its setting through a restart |
| PB3 | Battery voltage, channel 6. About 786 of 1023 with a battery in use; which voltage that is: open | Likely |
| PA1 | Another voltage, channel 0. Near 0 in test 1, purpose open | Open |
| PA3, PA4 | The knob for channels: both high at rest, one after the other low with each step. To the right PA3 goes low first, as far as test 2 showed. It must be looked at more often than every few milliseconds: test 2 lost quick clicks while it was drawing | Sure |
| PB5 | Receive lamp: on while a signal opens the squelch | Likely |
| PR1 | Speaker amplifier, on when high. The sound comes straight from the radio chip, not through the processor. The PR pins are in the power part: out is register 8099, direction 809A, one bit each | Likely |
| PR0 | Transmit lamp: switched on where the program begins to transmit | Likely |
| PC7 | An output, purpose open | Open |

Transmit power goes through the radio chip (register 36), as in Radtel's published source. Its outputs also switch the receive and transmit
paths of the bands there; not compared for this radio yet. Open: microphone path.

The keypad has 20 places, all confirmed on a real radio. VFO/MR and OK are the two halves of one button, and so are A/B and EXIT:

| Low | PA6 | PA7 | PA8 | PA9 |
|---|---|---|---|---|
| PC5 | OK | 1 | 4 | 7 |
| PC4 | up | 2 | 5 | 8 |
| PC3 | down | 3 | 6 | 9 |
| PC2 | EXIT | * | 0 | VFO/MR |
| ground, always | A/B | side, lower | side, upper (orange) | # |

The lock is printed on #, FM on 0.

**The pins keep their settings through a restart**, and so do the registers of the radio chip and the picture on the screen. The watchdog is on, with 4 seconds.

## Receiving

After switching on, the radio chip knows nothing, and the update mode doesn't set it up: register 30 is 0 then, 67 reads 0 and 65 reads 127. (In test 1 it was still set up from before.) The settings are in
`setup` in `source/test/board.c`: reset with 8000 and 0 in register 0, then the list, and 37 = 9F1F to receive. From the maker's program:

| Register | For |
|---|---|
| 38, 39 | Frequency in steps of 10 Hz, low and high half. Then 30 to 0, 0200 and BFF1 |
| 33 | Switches on the chip's pins. Receiving: 10 from 100 to 300 MHz, 20 above. **04 and 08 feed the two power stages** (up to 300 MHz, above). The upper half connects each of them when its bit is 0 |
| 43 | 3028 for wide FM |
| 47 | 6142 sound on, 6042 off |
| 67, 65 | Signal strength (9 bits), noise (7 bits) |

## The flash memory in the processor

**It doesn't begin at the same place in every radio.** It can begin at 0, 0x1000 or 0x10000, and everything behind moves along. The start program is told by the chip where it is, and Radtel's file has the
firmware for all of them. The loader looks at the three places one after the other: the entries at 0x20 and 0x00 from there must have the right checksums. So a program must read the places from the radio's own
lists and never assume them: the entry at 0x60 gives the list of the program area, and there `VM` has its place and length as real addresses, the others count from that list.

| Version in the file | Begins at | Smallest step | List of the program area | VM | Memory |
|---|---|---|---|---|---|
| `flash.bin` | 0 | 4096 | 0x3000 | 0xCF000 to 0xEB000 | 1 MB |
| `flash2.bin` | 0 | 256 | 0x2200 | 0xCF000 to 0xEC000 | 1 MB |
| `flash3.bin` | 0x10000 | 4096 | 0x13000 | 0xDF000 to 0x1EB000 | 2 MB |
| `flash4.bin` | 0x10000 | 256 | 0x12200 | 0xDF000 to 0x1EC000 | 2 MB |
| `flash5.bin` | 0x1000 | 4096 | 0x4000 | 0xD0000 to 0xEC000 | 1 MB |
| `flash6.bin` | 0x1000 | 256 | 0x3200 | 0xD0000 to 0xEC000 | 1 MB |

The owner's radio has a memory of 1 MB that answers 9F with 85 60 14, and doesn't seem to begin at 0: test 2 looked only there and stopped, just as it does on a
computer with a memory that begins at 0x1000. Most likely it is the kind of `flash5.bin`; test 3 tells.
**All places below are those of `flash.bin`.**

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

The processor reaches it through its unit SPI0. The select line is PA13 or PD3: bit 16 of the register IOMAP CON0 tells which, and on the real radio it is PA13. Before the first command it may
still be in a fast reading mode: send FF four times, then AB FF FF FF.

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
- **`flash.bin`, `flash2.bin` to `flash6.bin`:** the whole firmware, six times, for flash memories that begin at different places and are divided in different ways: the table above. The loader takes the one that fits.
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

112 bytes, 256 bytes before the end of VM (0xEAF00 in V1.20P, 0xEBF00 if the memory begins at 0x1000), and also in the memory, which lasts through a restart. It is `UPDATA_PARM` in
`include_lib/update/update.h` of the SDK: checksum of bytes 2 to 79, 5A04 for the cable, 5A01 for ready, 5441, at 40 the pin for sending (61), at 44 the one for receiving (62),
at 48 the speed, at 72 the place of the loader. The maker's update mode puts the loader as far to the end as its length allows, in whole steps of the table above. There, 32 bytes come first: checksum of what follows, FFFF, place, length with these 32 bytes, 41 FF FF FF, `LOADER.BIN`.

### If it breaks off

The start program looks at the note in the memory first. Without one it checks the list of the program area at 0x3000. If that is in order, it starts the radio program. If
not, it searches the end of every 4 KB block for the note and starts the loader, as often as the radio is switched on.

The loader erases the block at 0x3000 first, writes from the end to the start, and writes that list last. So:

- Before it begins to erase, the old firmware still starts
- From then on, the radio starts the loader, and the update can be repeated until it works. The screen stays empty
- **One moment isn't covered:** the last 512 bytes are written as two pages, 0x3000 and then 0x3100. If the power fails between the two, about a thousandth of a second, the list is in order
  but the start of the program is missing. The cable can't repair that. A pulled plug can't cause it, because both pages are already in the radio by then
- **A radio with the smaller step** can get the other division: with a memory chip that answers 85 60 14, the loader took the version with steps of 4096 and wrote everything again, the start program
  too. A power cut in that moment can't be repaired over the cable. Seen on a computer only. A radio that says "had this exact firmware already" isn't one of them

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
right firmware was in the flash every time. That was with a memory that begins at 0. With one that begins at 0x1000: another version, a shorter one, and five power cuts, all right as well. This can't show a wrong idea about the hardware, and writing wasn't tried on a real radio. The simulation needs the maker's files, so it isn't here.

## Test programs

The update mode only looks for a part `ota.bin` with a program named `uart_user.bin` in it. It does without any `flash.bin`, and it doesn't check who made the program, only its
checksum. So a file with nothing but our own program in it is fetched, kept in VM, and started once from the memory at 0x9000, in the place of the loader. The program area isn't touched.
After switching off and on, the start program finds the maker's firmware in order and starts it.

- `source/build.sh` makes such a file from `source/test/`, `source/pack.py` packs it. KITSUNE CPS sends it and shows the lines of text it reports (Firmware page, 2.96 and later)
- A test program clears the note in the memory first, so that every restart leads to the maker's firmware. PB11 stays on through the restart, so the program itself must switch the radio off when the knob is turned (PB6), by
  letting PB11 go. Test 1 didn't: there the battery is the only sure switch
- It resets the watchdog (register 80 of the power part, bit 6) and has no loop that can wait forever
- Writing to the radio chip goes through one function, `radiowrite` in `source/test/board.c`. It refuses everything that could transmit: the transmit bits of 30, the switches 04 and 08 of 33, and
  every register that isn't needed for receiving
- The messages are packed like those of the update: `4D` and a line of text from the radio, `4D 50` from the computer as a sign of life
- **Test 1** (December 28, 2026): screen, keys, lamp, light, voltages, radio chip, cable in both directions. **Works on a real radio.** Its source is in the history of this repository
- **Test 2** (December 28, 2026), on a real radio: MIKA's own update mode stopped at its first check, because it expected the memory to begin at 0. **Nothing was written.** The radio chip wasn't set up, so
  the signal was 0 everywhere. Knob, keys and battery worked, and Radtel's firmware was back after switching off and on
- **Test 3**: MIKA's own update mode, `source/test/update.c`, and receiving. Started by the maker's update mode, it reads the places from the radio's lists and fetches itself a second time from the computer.
  Then it compares: the maker's update mode has just written the same program, and it must be found, byte for byte, where its note says. Only then does it write itself into the last 20 KB of VM, leave the note
  and restart. When it says "update mode works", the start program has started it from there. Then it sets up the radio chip and plays weather radio. While the plug is out it keeps its report and sends it later.
  Tried on a computer: all six kinds of memory, a bad cable, a silent computer, damaged lists, both kinds of select pin, and the power cut off at 56 different steps; the maker's firmware stayed untouched
  every time. **Not on a real radio yet**

## Tools

- Compiler for Linux: https://pkgman.jieliapp.com/s/linux-toolchain, unpacked as `/opt/jieli`. It has a disassembler too
- Packing tools for Linux: https://pkgman.jieliapp.com/s/linux-postbuild, unpacked as `/opt/utils`
- Both lead to files on `jl-update.oss-cn-shenzhen.aliyuncs.com`. Don't put them in this repository: no license to share them was found
- Chip SDK with drivers and Bluetooth: https://github.com/Jieli-Tech/fw-AC63_BT_SDK (Apache License 2.0). Its example `ac635n_spp_and_le` was
  compiled and linked with these tools; packing it wasn't tried
- Reading the maker's files: https://github.com/kagaimiq/jl-misctools and https://github.com/kagaimiq/jielie

## Before any firmware goes on a radio

1. KITSUNE CPS can put the maker's V1.20P back from a Mac, since 2.88. The way works on a real radio, see above; writing a different version was tried only on a computer
2. The way back for a radio that doesn't start is understood: above. It works as long as the start program stays and the update wasn't finished
3. A finished update with a firmware that hangs is another matter: then only that firmware's own update mode helps. So the first own firmware looks at the two side keys
   before anything else and has this update mode, does as little as possible besides, and never transmits. It keeps the maker's start program. That update mode is tried as a test
   program from the memory before
