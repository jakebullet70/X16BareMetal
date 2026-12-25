# Veranda on 6502DOS

Veranda 1.1.1 runs under the X16's stock ROM. This file lists what 6502DOS lacks to run it. There are two ways:

- **Way A, add.** 6502DOS gets the stock ROM's calls. The released Veranda runs as it is.
- **Way B, port.** Veranda's source changes to 6502DOS's own calls. Every Veranda program is built again.

List 1 is needed for both ways. List 2 is for way A only, list 3 for way B only. The rows of list 1 marked Done are built, and nothing else. Today Veranda runs
from the boot menu, under the stock ROM.

The facts come from the source in `C:\dev\veranda` and `C:\dev\6502DOS`. "F" numbers are items of 6502DOS's `docs/TODO.md`.

## What Veranda takes from the ROM

- Its kernel, loader and desktop have 161 calls to 30 ROM entries, in 21 files. About 120 of the calls are for files.
- 19 of its 40 program folders name the ROM's calls or its other banks: `about`, `calc`, `claude`, `composer`, `console`, `edit`,
  `ftp`, `gemini`, `gopher`, `irc`, `midiplay`, `notepad`, `pdf`, `pixel`, `radio`, `sysui`, `term`, `vbasic` and `web`. The Shop
  programs with a repository of their own are not counted.
- It hooks three of the ROM's vectors: the interrupt at `$0314`, BRK at `$0316` and the keyboard at `$032E`.
- It does not use the ROM's GEOS bank.

## 1. Needed for both ways, in 6502DOS

| # | What | 6502DOS now | Needed |
|---|---|---|---|
| 1 | Zero page | Done: the kernel uses `$80-$A8` only (F39). | Veranda's programs use `$A9-$FF`. |
| 2 | Low RAM | Done: `$0400-$07FF` belongs to the program (F39). `exec` writes the command tail at `$0780` and a byte at `$0701` before the start, and nothing after it. | Veranda clears `$0400-$07FF` and keeps 77 public variables there. |
| 3 | RAM banks | Done: 6502DOS keeps bank 0 and the last banks of the machine, and all between them are free (F41). `MEMTOP` is to give the number of free banks plus 1. | Veranda uses bank 1 for the program that runs. It takes 19 banks below the number from `MEMTOP`, or 20 with 128 banks and more, and hands out the others from bank 2 up. A program that ended with `keep` holds low banks, which Veranda overwrites; the start program of row 10 checks for one. |
| 4 | Interrupt hook | Done: `setvect` with vector 0 (F3). | A program's routine runs at each VSYNC. |
| 5 | BRK hook | Done: `setvect` with vector 3 (F40). | Veranda's crash box gets the BRK. |
| 6 | Mouse | Done: functions `mouse` and `mouseget` of call 61, `vera` (F38). | Position, buttons and wheel, read from the SMC over I2C, and a pointer sprite. |
| 7 | Keys | Done: the VSYNC interrupt reads them into a ring (F37). | Read in the interrupt, so that no key is lost while a program works. |
| 8 | File names | 32 characters. A longer name shows as its short alias. | Veranda allows 63. On its card, 9 names are longer than 32, all of them manual pages. |
| 9 | Screen after the end | `exit` puts screen 0 back after 6502DOS's own bitmap screens. | Font, text map, palette, sprites and both layers set again after a program that changed all of them. |
| 10 | Start | `exec` runs a file that starts with a BASIC `SYS` line, as `VERANDA.PRG` does. | A small `VERANDA.COM`: changes to `/VERANDA` and starts it. |

6502DOS's call table is full, 64 of 64 (F11). A new call becomes a function of a call that takes a function number in Y, as the mouse did.

## 2. Way A: add the stock ROM's calls

| # | What | Detail |
|---|---|---|
| 1 | The call entries | 30 entries at the stock addresses in ROM bank 0, listed below, and 5 for programs. Bank 0 has 4,416 bytes free, so the code behind them goes in a new ROM bank, 9 or up. |
| 2 | Files the Commodore way | Channels with `OPEN`, `CHKIN`, `CHRIN` and `CLOSE` on top of 6502DOS's handles. Names with `,S,R`, `,S,W`, `,S,M` and `@:`. |
| 3 | The command channel | `CD:`, `MD:`, `RD:`, `S:`, `R:`, `P` for the position, `T` to tell it, and the status text with the numbers 00, 62, 63 and 70. |
| 4 | Folder listings | `$` and the long form `$=L`, as BASIC program text. |
| 5 | Block reads and writes | `MACPTR` and `MCIOUT`, into banked RAM too. |
| 6 | RAM vectors | `$0314`, `$0316` and `$032E` as in the stock ROM. 6502DOS's gate at `$0310-$033C` lies there now and moves. Its call entries at `$0340-$03FF` can stay. The stock math calls use `$03CA-$03CE`, so the entries are written again when Veranda ends. |
| 7 | Keyboard | ISO character codes, the stock modifier bits, key-up codes for the hook, and the stock key maps. 6502DOS has the US layout and IBM scan codes. |
| 8 | Clock, memory top, restart | The stock forms of the date and time calls, `MEMTOP` with the number of RAM banks, and power off and reset through the SMC. |
| 9 | "Back to BASIC" | `CINT` and `ENTER_BASIC` start the 6502DOS shell. |
| 10 | ROM banks for programs | Bank 4 with the math calls, bank 6 with the fonts and bank 10 with the sound calls. 6502DOS has its shell in banks 3 and 4 and XBASE in banks 6 to 8, so both move. |

[VERANDA.ROM.md](VERANDA.ROM.md) has each entry: its address, what goes in, what comes back, what Veranda relies on, and what
lies in its place in 6502DOS now.

The entries, with the number of calls in Veranda's kernel, loader and desktop:

| Use | Entries |
|---|---|
| Files | `CHRIN` 34, `CLRCHN` 18, `READST` 14, `CHROUT` 10, `CHKIN` 9, `CLOSE` 8, `SETNAM` 8, `SETLFS` 8, `OPEN` 6, `CHKOUT` 5, `LOAD` 2, `MACPTR` 2, `MCIOUT` 1 |
| Keys | `KBDBUF_PUT` 4, `KBDBUF_GET_MODIFIERS` 3, `GETIN` 2 |
| Mouse | `MOUSE_CONFIG` 2, `MOUSE_GET` 1 |
| Memory | `MEMORY_CRC` 8, `MEMTOP` 6, `MEMORY_FILL` 1 |
| Clock | `CLOCK_GET_DATE_TIME` 1, `CLOCK_SET_DATE_TIME` 1 |
| Screen, start and end | `CINT`, `ENTER_BASIC`, `RESTOR`, `SETMSG`, `PLOT`, `SCREEN`, `I2C_WRITE_BYTE`, 1 each |

Programs add `RDTIM`, `JOYSTICK_GET`, `KBDBUF_PEEK`, the key map call, `I2C_READ_BYTE` and the ROM's version byte at `$FF80`.

Still missing after way A: a stock `.PRG` program started from Veranda's desktop. The desktop hands it to BASIC.

Before any code or data from the stock ROM's banks 4, 6 and 10 goes into 6502DOS, its license needs a check.

## 3. Way B: port Veranda

In 6502DOS, on top of list 1:

| # | What | Detail |
|---|---|---|
| 1 | Joystick calls | For Veranda's games. 6502DOS has none. |
| 2 | Letters outside ASCII | An ISO font, for the programs that take it from ROM bank 6. 6502DOS has CP437. |

In Veranda:

| # | What | Where | Change |
|---|---|---|---|
| 1 | Files | `kernel/f/stream.s`, `kernel/f/cvt.s`, `kernel/f/rec.s`, `kernel/t/font.s`, `kernel/w/task.s`, `kernel/res/xfer.s`, `kernel/p/` | `open`, `read`, `write`, `seek`, `delete`, `rename`, `mkdir`, `rmdir` and `chdir` of 6502DOS. The largest part. |
| 2 | Folder listings | `kernel/f/stream.s` | `findfirst` and `findnext`. The desktop and 8 programs read the lines of `$=L` as text, so the kernel makes the same lines. |
| 3 | Start | `loader/loader.s` | `VERANDA.SYS` read with 6502DOS's calls, and the RAM banks taken with `bank_alloc`. |
| 4 | RAM banks | `kernel/w/banks.s` | The banks that belong to 6502DOS marked as used. |
| 5 | Interrupt and crash box | `kernel/res/irq.s`, `kernel/res/crash.s` | The hooks of list 1. |
| 6 | Keys | `kernel/res/mainloop.s`, `kernel/x/input.s`, `kernel/c/dlgfit.s` | `con_getkey` with its scan codes in place of `GETIN` and the key hook. |
| 7 | Mouse and clock | `kernel/x/input.s`, `kernel/s/init.s` | 6502DOS's calls. |
| 8 | End | `kernel/w/basic.s`, `kernel/s/down.s`, `kernel/t/reentry.s`, `loader/rboot.s` | `exit` to the shell. The way that keeps Veranda in memory while BASIC runs goes away. |
| 9 | Memory helpers | `kernel/c/short.s`, `kernel/f/load.s` | Routines of its own for the ROM's checksum and fill. |
| 10 | `.PRG` programs | `shell/prg.c` | Left out: it needs BASIC. |
| 11 | Programs | The 19 folders in `apps/`, and `sdk/lib` | ROM calls and ROM banks replaced. Calculator and VeraBASIC need a math library. Composer, the MIDI player and Radio need sound code of their own. |
| 12 | Build | The kernel, the SDK, all programs, and the ones in other repositories | Built again with cc65. Veranda Update and the Shop fetch the stock builds, so both are switched off or get a server of their own. |

## The two ways side by side

| | Way A, add | Way B, port |
|---|---|---|
| Changes in 6502DOS | Lists 1 and 2 | List 1, a little more |
| Changes in Veranda | None | List 3 |
| Released programs and updates | Work | Do not work |
| 6502DOS's own programs | Run as they are | The same |
| What is left out | Stock `.PRG` programs | The same, and each program that is not ported |

The interrupt hook and the mouse are on 6502DOS's own to-do list, F3 and F10. Its own programs can use both, with or
without Veranda.
