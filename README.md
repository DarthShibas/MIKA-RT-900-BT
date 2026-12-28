# MIKA for the Radtel RT-900 BT

> **There is no firmware here, and it isn't certain that there will be.** This radio is still being looked into.

This is the place for MIKA, free firmware, on the Radtel RT-900 BT, the model with Bluetooth. Independent and unofficial: not made or
endorsed by the maker.

**What works today:** [KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-Amateur-Radio-CPS), a free Mac program, edits this radio's 999 channels, its
settings and its side keys through the programming cable, and backs it up, calibration included. The radio keeps its maker's firmware for
that, V1.20P (menu 49 shows the version). Reading and writing are confirmed on a real radio.

It can also put Radtel's own firmware back on the radio, from Radtel's update file, and repair an update that broke off. That was tried with Radtel's own
update programs, run on a computer, but **not on a real radio yet**.

**Why MIKA is harder here:** the RT-900 BT has another kind of processor than the RT-900 without Bluetooth and than the other MIKA radios, a
Bluetooth chip by JieLi. Firmware for one of the two models doesn't run on the other: never install it there.

**How far it is:** the compiler for this processor works, most of the wiring is known from the maker's firmware, and so is the way an update gets into the radio. Next, putting
Radtel's firmware back has to work on a real radio. Only then can a first small firmware be tried, one that never transmits.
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
