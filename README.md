# MIKA for the Radtel RT-900 BT

> **There is no firmware here, and it isn't certain that there will be.** This radio is still being looked into.

This is the place for MIKA, free firmware, on the Radtel RT-900 BT, the model with Bluetooth. Independent and unofficial: not made or
endorsed by the maker.

**What works today:** [KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-Amateur-Radio-CPS), a free Mac program, edits this radio's 999 channels, its
settings and its side keys through the programming cable, and backs it up, calibration included. The radio keeps its maker's firmware for
that, V1.20P (menu 49 shows the version). Reading and writing are confirmed on a real radio.

It can also put Radtel's own firmware back on the radio, from Radtel's update file, and repair an update that broke off. On a real radio that already had V1.20P the whole
way worked: the update mode, the loader over the cable, and the comparison with the file. Nothing had to be written there. Writing another version, and the repair, were tried
with Radtel's own update programs, run on a computer.

**Why MIKA is harder here:** the RT-900 BT has another kind of processor than the RT-900 without Bluetooth and than the other MIKA radios, a
Bluetooth chip by JieLi. Firmware for one of the two models doesn't run on the other: never install it there.

**How far it is:** the compiler for this processor works, most of the wiring is known from the maker's firmware, and so is the way an update gets into the radio. Now small test
programs find out the rest. They run from the radio's memory only: they never transmit, they replace nothing, and after switching the radio off and on, Radtel's firmware is back.
They come with KITSUNE CPS 2.96 or later: RT-900 BT, Firmware, **Get the newest test program…**. Their source is in [`source`](source).

| Program | What it tries | Where it was tried |
|---|---|---|
| MIKA test 1 | Screen, light, all 20 keys, radio chip, voltages, cable | Works on a real radio |
| MIKA test 2 | MIKA's own update mode, and weather radio | On a real radio, in part: the update mode stopped at its first check, before it wrote anything, and the radio chip wasn't switched on. Both are understood |
| MIKA test 3 | The same again, with both put right | On a computer, with Radtel's own update mode. Not on a real radio yet |

[What is known about the hardware](docs/hardware.md)

What MIKA and KITSUNE look like can be seen on the pages that are ready:

| Radio | Firmware |
|---|---|
| The Mac program for all of them | [KITSUNE-Amateur-Radio-CPS](https://github.com/DarthShibas/KITSUNE-Amateur-Radio-CPS) |
| Radtel RT-752 | [MIKA-RT-752](https://github.com/DarthShibas/MIKA-RT-752) |
| Radtel RT-890 | [MIKA-RT-890](https://github.com/DarthShibas/MIKA-RT-890) |
| Radtel RT-4D | [KITSUNE-RT-4D](https://github.com/DarthShibas/KITSUNE-RT-4D) |
| KSUN UV60D (Quansheng UV-K5) | [KITSUNE-UV-60D](https://github.com/DarthShibas/KITSUNE-UV-60D) |
| MIKA ATS25X1, a receiver | [MIKA-ATS25X1](https://github.com/DarthShibas/MIKA-ATS25X1) |

## License

Apache License 2.0, see `LICENSE`. The names and places of the processor's registers are from JieLi's SDK, under the same license.
