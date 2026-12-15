# Handoff

The plan is `docs/PLAN.md`. This file holds the current state only.

## State

- The folder is set up. No project code is written. There is no git repo.
- `payload/` holds 6502DOS 0.1.3 Beta 3: `6502DOS.ROM`, `SD.IMG`, `LICENSE` and `NOTICE`, copied
  from `C:\dev\6502DOS\build\release`.
- `tools/mksd.py` is a copy from `C:\dev\6502DOS\tools`.
- `REF.BAT` runs the payload in the PC's x16emu R49 on a copy of the card.
- `upstream/circle` is Circle at `Step51.1.1-1-g20bc3101`, commit
  `20bc3101116de089a9a6deb6d5d909725cbf26be`. Its `Config.mk` comes from
  `./configure -r 3 -p aarch64-none-elf- --qemu`. The libraries and `sample/08-usbkeyboard` are
  built. That sample's `kernel8.img` is 238,888 bytes.
- `sample/08-usbkeyboard` boots in QEMU `raspi3b` with `-device usb-kbd -display none` and
  `-append logdev=ttyS1`. The serial log shows the QEMU USB keyboard at 1.91 s and "Just type
  something!" at 2.07 s. Keys sent with the monitor command `sendkey` appear on the screen. Circle
  reports `SpeedFactor is 1.53` under QEMU.
- The Arm GNU toolchain 15.2.Rel1 `aarch64-none-elf` is in
  `C:\8bitProgramming\arm-gnu-toolchain-15.2.rel1-aarch64-none-elf`. Its `bin` is on the user PATH.
  Circle 51.1.1 is tested with this version.
- QEMU 11.0.91 is in `C:\Program Files\qemu`. It has the machines `raspi3b` and `raspi4b`.
  `raspi4b` has no working USB.

## Build baselines

| Build                                                          | Command, from `upstream/circle`                  | Time |
|----------------------------------------------------------------|--------------------------------------------------|------|
| Circle libraries and `sample/08-usbkeyboard`, clean, Pi 3 QEMU | `./makeall -j8`, then `make -j8` in the sample   | 26 s |

## Open questions

PLAN section 5 lists them. None blocks phase 0. The target is the Pi 4. Both ROMs are in scope.
The user has no serial adapter.

## Resume here

PLAN phase 0, step 1: read the two SDL-on-Circle repos and the BMC64 Pi 4 fork named in PLAN
section 7.
