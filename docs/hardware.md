# RT-900 BT: what is known about the hardware

Found on December 27, 2026 by studying the maker's firmware V1.20P (board H1.1B) and its update program. Facts for writing own firmware; none of
the maker's code or files is here. **Nothing was measured on a board or tried on a radio yet.**

## Chips

| Part | Finding | How sure |
|---|---|---|
| Processor | JieLi AC695X, family BR23, instruction set pi32v2 | Named in the firmware file |
| Radio chip | BK4819 family | Register values match the BK4819 driver Radtel published for the RT-900 without Bluetooth |
| Screen | ST7735 type | Its commands (2A, 2B, 2C, 11, 29, 36, 3A, B1, E0) are sent to it |
| Memory chip | SPI flash on the same bus as the screen | Block erase (52 and a 24-bit address) is sent to it |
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
| PB7 | Screen light | Sure: follows the light setting |
| PB6 | Power switch, high when it is turned off | Likely |
| PB11 | Holds the power on; low switches the radio off | Likely |
| PB5 | Receive lamp: on while a signal opens the squelch | Likely |
| PR1 | Speaker amplifier | Likely |
| PR0 | An output, perhaps the transmit lamp | Open |
| PC7, PA3, PA4 | Used, purpose open | Open |

Transmit power goes through the radio chip (register 36), as in Radtel's published source. Its outputs also switch the receive and transmit
paths of the bands there; not compared for this radio yet. Open: microphone path, battery voltage, which SPI unit is used.

## The update file (.anc)

- A JieLi UFW container. Six memory images for differently coded chips, and the small loaders for updating
- The maker's mask lies over it, in blocks of 1024 bytes, except the first two and last two: block number modulo 3 is 0: none, 1: `KDHT`,
  2: `RBGI`. A byte is combined (XOR) with the letter at its place, unless it is 00, FF, the letter or its complement
- Without the mask, the checksums inside the container can be checked, and JieLi's own scrambling follows

## The update cable protocol

Read in the update program, not tried. It starts at 9600 baud, 8N1, DTR and RTS on.

- Every message: `AA 55`, length (2 bytes), content, CRC-16 (polynomial 1021, start 0, over everything before it). Low byte first
- The radio asks and the computer answers. The first byte of the content says what it is
- `06`: computer asks for the update mode. Only with the normal start, not for a radio that doesn't start any more
- `01`: start. The computer answers with the speed (4 bytes): first 10000, then the chosen 57600 or 115200, and changes to it
- `02`: the radio asks for data: address (4), length (4). The answer repeats both and adds the data, from the file without its mask
- `03`: finished. `04`: still there
- Without an answer for 2 seconds the last message is sent again, five times

For a radio that doesn't start, the update program waits for the radio to speak first. Whether this always works is not known.

## Tools

- Compiler for Linux: https://pkgman.jieliapp.com/s/linux-toolchain, unpacked as `/opt/jieli`. It has a disassembler too
- Packing tools for Linux: https://pkgman.jieliapp.com/s/linux-postbuild, unpacked as `/opt/utils`
- Both lead to files on `jl-update.oss-cn-shenzhen.aliyuncs.com`. Don't put them in this repository: no license to share them was found
- Chip SDK with drivers and Bluetooth: https://github.com/Jieli-Tech/fw-AC63_BT_SDK (Apache License 2.0). Its example `ac635n_spp_and_le` was
  compiled and linked with these tools; packing it wasn't tried
- Reading the maker's files: https://github.com/kagaimiq/jl-misctools and https://github.com/kagaimiq/jielie

## Before anything goes on a radio

1. KITSUNE CPS can put the maker's V1.20P back from a Mac, tried on the real radio
2. The way back for a radio that doesn't start is understood
3. The first own firmware does as little as possible, and never transmits
