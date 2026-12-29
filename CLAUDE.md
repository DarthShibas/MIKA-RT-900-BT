# MIKA for the Radtel RT-900 BT: how to work here

- There is no firmware yet, only test programs that run from the memory: `source/`, and "Test programs" in `docs/hardware.md`. Publish one with `cps/release_firmware.py --test` in
  KITSUNE-Amateur-Radio-CPS, each with a new version (MIKA v0.1, v0.2 …). They never transmit and never write to the flash memory unless the owner knows and agrees
- Buttons: VFO/MR and OK are the two halves of one button, and so are A/B and EXIT. The lock is printed on #, FM on 0, so the lock goes on held # here
- PTT and the cable share a line: transmit only when PTT stays low, and never while a computer talks
- For the first firmware, begin with the page of a finished radio, for example MIKA-RT-890, and use its layout
- Copy `tools/check_page.py` and `tools/page.json` from there with the first version, and add a `CHANGELOG.md`
- Read `docs/hardware.md` first: chips, pins, update file, cable protocol and tools, with how sure each is. Keep it up to date
- The processor is a JieLi AC695X, not the ARM chip of the RT-900 without Bluetooth: Radtel's published source is for that other model
- Order of work: putting the maker's firmware back from a Mac (done: KITSUNE CPS 2.88, the owner's radio said it had this version already), then test programs that run from the
  memory only and never transmit, then a first small firmware without transmitting, then the rest
- The first thing any firmware of ours does is look at the two side keys and go into the update mode when both are held. JieLi's published source for it is `apps/common/update/uart_update.c`
  in their SDK. The maker's start program stays
- The memory doesn't begin at the same place in every radio: read every place from the radio's own lists, as `layout()` in `source/test/update.c` does. Before writing, check that what is there is what you expect
- With the plug in, the radio's speaker is off: anything to be heard needs the plug out, and a report that waits
- Radtel's firmware file, parts of it and anything unpacked from it never go into the repository, only facts about it
- Until there is firmware, KITSUNE CPS handles the radio with its maker's firmware: `cps/radios/rt900bt.js` in KITSUNE-Amateur-Radio-CPS
- Don't promise firmware on the page before it is certain that it can be built and that a failed update can be repaired

<!-- shared: the text below is the same in every MIKA and KITSUNE repository. Change it in all of them. -->
## The front page is part of every update

An update isn't finished until GitHub shows it. With **every** change that reaches a radio:

1. Raise the version in the source, build, test, and put the new firmware file in place of the old one.
2. `README.md` describes what the current version does, as a whole. Change Highlights, keys, settings, power, limits and install steps
   wherever the update made them different. Nothing outdated stays.
3. `README.md` has one "New in" section, for the current version. The one before moves to the top of `CHANGELOG.md`, which has them all.
4. Take new pictures from the released firmware if a screen has changed. Then set `pictures` in `tools/page.json`.
5. `python3 tools/check_page.py` must say ok.
6. Fetch first, because other chats push here too, and keep their changes. Then push to `main`.
7. If the radio is in KITSUNE CPS, its firmware goes there too: in KITSUNE-Amateur-Radio-CPS run `cps/release_firmware.py` with the file and what is
   new, and push. **No new version of the program for that**; only when a page, a setting or a text of the program has to change: `cps/release.py`
   first, then the firmware with `--cps` and that version. The tables on that page are brought up to date.

Order of the page: icon, title with the version, what it is and that it is unofficial, how far it is tested, pictures, **Highlights** with
the best first, **New in**, **Install** (update mode, broken-off update, going back), **Buttons and settings**, **Transmit power**, **When it
transmits**, **What it can't do**, **Build**, **The other radios**, **License**. A receiver leaves out the two about transmitting.

## The same on every radio that transmits

- **Buttons:** upper side key power, held spectrum. Lower side key weather, held monitor. EXIT goes back, and on the main screen
  switches A/B. `*` scans, held it locks the keys, unless the lock is printed on another key. `#` channels or VFO, in FM the list or
  the frequency. Held digits: 0 FM broadcast, 1 scan, 2 A/B, 3 channels or VFO, 4 copy frequency, 5 weather, 6 power, 7 VOX, 8 reverse
- **Power:** Low 1 W, Medium half of High, High all the radio has. No others, on every radio we have and every new one. They are fixed in the
  firmware: nobody has to measure or set anything. GMRS 8 to 14: at most half a watt, narrow; a radio that can't do that reliably stays below
- **Spectrum:** opening it, another band (2 and 5), and UP or DOWN held scan the whole band once, from its lower to its upper end, whatever is
  heard on the way. It shows SCAN and how far it is, and at the end how many peaks there are. Then the picture stays. UP and DOWN go from peak
  to peak and listen. 6 and 9 raise and lower the red line at once, 3 dB each, 0 to 40 dB above the noise
- **FM broadcast:** 40 stations with names, RDS where the chip has it
- **Update mode:** hold PTT and switch on. The maker's own loader is never overwritten
- **Lamp:** green while a computer reads, red while it writes, flashing during an update and while scanning ("Scan lamp", on as standard)
- **Standard settings:** transmit limit 3 minutes, light 30 seconds, dual watch, key beep, quiet tail and battery saver on, scan goes on
  after the signal, VOX, roger beep and weather alert off
- **Sounds:** startup beep, key beep and voice prompts, each with its own switch, in the group Sounds of KITSUNE CPS, in this order. Where a
  radio doesn't make one of them, the line stays and says so
- **Every setting and button is in KITSUNE CPS too**, with the same name
- Where a radio can't do one of these, its page says so

## Working with the owner

- **Don't ask for power measurements** on the radios we have (decided December 27, 2026): RT-4D, RT-890, RT-752, UV60D, UV-13 Pro. The powers
  stay as they are. What wasn't measured stays marked as calculated on the pages. Other tests are fine
- A new radio gets basic tests
- One radio at a time. Don't start on another one, or bring one up, until the owner says so

## Always

- Plain English, for people who use radios. Say honestly what was measured, what was tried on a real radio, and what only in an emulator
- No personal data: made-up channel names and stations, no backups, no call signs, no place names of the owner
- No code or files of the makers. Keep the credits and licenses of others
<!-- end of shared -->
