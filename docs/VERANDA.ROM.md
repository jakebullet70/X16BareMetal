# The ROM calls Veranda needs

This file lists each call of the stock ROM that Veranda 1.1.1 makes, with what goes in, what comes back and what Veranda
relies on. It is the detail for way A in [VERANDA.md](VERANDA.md): 6502DOS gets these calls and the released Veranda runs as
it is. Nothing here is built.

The uses come from the source in `C:\dev\veranda`. The contracts come from the X16 Programmer's Reference, chapters 5, 6, 11
and 13, in `C:\8bitProgramming\x16-docs`. "Uses" counts the calls in Veranda's kernel, loader and desktop. A name after a dash
is a program or the SDK's library.

There are 35 entries: 30 for the kernel, loader and desktop, and 5 more for programs.

## Rules for every entry

- An entry is a `jmp` at the stock address in ROM bank 0. Veranda calls it with ROM bank 0 selected.
- Veranda's kernel runs in RAM banks at `$A000-$BFFF`. An entry returns with the caller's RAM bank selected. `MACPTR`,
  `MCIOUT` and `LOAD` are the exceptions, see their rows.
- The zero page `$22-$7F` and `$A9-$FF` and the RAM `$0400-$9EFF` stay as they are, but for the results listed here.
- `r0` to `r15` are at `$02-$21`, as in 6502DOS.
- An entry can be interrupted. Veranda's interrupt routine runs the ROM's handler, which reads the keyboard and the mouse.
- `KBDBUF_PUT` and `KBDBUF_GET_MODIFIERS` are called from the interrupt too.

## Files

The device is always 8.

| Entry | Address | Uses | In | Out | Veranda relies on |
|---|---|---|---|---|---|
| `SETNAM` | `$FFBD` | 8 | `A` length, `X Y` address | none | Length 0 opens the command channel. The longest name with its options is 80 characters. |
| `SETLFS` | `$FFBA` | 8 | `A` file number, `X` device, `Y` secondary address | none | `Y` is 0 for a listing, 15 for the command channel, else the file number. For `LOAD` it is 1. |
| `OPEN` | `$FFC0` | 6 | none | carry set: no device | Carry stays clear for a file that is not there. The status on the command channel tells, 62. |
| `CLOSE` | `$FFC3` | 8 | `A` file number | none | A number that is not open does nothing. The crash box and the way out close 1 to 15. |
| `CHKIN` | `$FFC6` | 9 | `X` file number | carry set: not open | `CHRIN` and `MACPTR` read from this file. |
| `CHKOUT` | `$FFC9` | 5 | `X` file number | carry set: not open | `CHROUT` and `MCIOUT` write to this file. |
| `CLRCHN` | `$FFCC` | 18 | none | none | Input is the keyboard and output the screen again. The files stay open and keep their positions. |
| `CHRIN` | `$FFCF` | 34 | none | `A` byte | Always after `CHKIN`. Veranda never reads a line from the screen with it. |
| `CHROUT` | `$FFD2` | 10 | `A` byte | none | To the file after `CHKOUT`, else to the screen. |
| `READST` | `$FFB7` | 14 | none | `A` status | `$40` comes with the last byte of the file. `$02` is a read past the end. `$01`, `$02` and `$80` are errors. |
| `LOAD` | `$FFD5` | 2 | `A` 0, secondary address 1 | carry set: not found | To the address in the file's first two bytes. Veranda looks for `TEST.PRG` at each start, and starts it when it is there. |
| `MACPTR` | `$FF44` | 2 | `A` count, 0 for up to 512; `X Y` address; carry clear | `X Y` bytes read; carry set: no block reads | At `$C000` it goes on at `$A000` in the next RAM bank and leaves that bank selected. |
| `MCIOUT` | `$FEB1` | 1 | `A` count, 1 to 255; `X Y` address; carry clear | `X Y` bytes written; carry set: no block writes | The same for writing. Veranda does not call it for a file open with `,M` or after a seek. |

The file numbers that can be open:

| Number | Use |
|---|---|
| 1 | `LOAD` |
| 2 | `VERANDA.SYS`, while the loader reads it |
| 2 to 4 | the streams of programs |
| 10 | a folder listing |
| 11 | Veranda's document files |
| 12 | the test before a delete, and the listing of the current path |
| 15 | the command channel. It stays open while Veranda runs. |

The stock ROM has room for four files at once. A fifth `OPEN` gives status 70.

### Names

| Form | Meaning |
|---|---|
| `NAME,S,R` | read |
| `@:NAME,S,W` | write, a new file or in place of the old one |
| `NAME,S,M` | read and write in place, with seek |
| `//DIR/SUB/:NAME,S,R` | the same with a path from the root |
| `@//DIR/SUB/:NAME,S,W` | writing with a path. The colon after `@` is left out. |

A name has at most 63 characters.

### The command channel

A command is written after `CHKOUT` 15 and ends at `CLRCHN`. `RBOOT` sends its `CD:` as the name of `OPEN` instead.

| Command | Meaning |
|---|---|
| `CD:path` | change the folder. The path is a name or starts at the root, `/VERANDA/APPS`. |
| `MD:path` | make a folder |
| `RD:path` | remove an empty folder |
| `S:name` | delete a file |
| `R:new=old` | rename. The two names have at most 77 characters together. |
| `P`, file number, 4 bytes | seek to the position, low byte first. All five bytes are binary. |
| `T`, file number | tell. The answer is a status of its own, below. |
| `R-H:name` | rename the card, from Disk Tools |

The status is a line of text that ends with a carriage return: `00, OK,00,00`. Two digits, a comma, the text, a comma, two
digits, a comma, two digits. Reading it sets it back to 00. Veranda reads it after each command, each `OPEN` and each `CLOSE`
of a stream.

| Number | Veranda takes it as |
|---|---|
| 00 to 19 | no error |
| 62 | file not found |
| 63 | file exists |
| 70 | too many files open |
| any other | a disk error |

The answer to `T` is `07,pppppppp ssssssss,00,00`: the position and the size of the file, each 8 hex digits.

### Folder listings

A listing is a file with number 10 or 12, secondary address 0 and one of these names:

| Name | Lists |
|---|---|
| `$` | the current folder |
| `$:pattern` | the names that match, with `*` |
| `$=L` | the current folder in the long form |
| `$=L:pattern` | both |
| `$=C` | the current folder's name, then each folder above it, up to `/` |

The bytes are a BASIC program:

1. Two bytes, the load address.
2. A line for the header, with the card's name in quotes.
3. A line for each file.
4. A line without quotes for the free space.
5. Two zero bytes.

A line is two bytes that are not both 0, the number as two bytes, low byte first, then the text up to a zero byte. The number
is the size in blocks of 256 bytes. The text has spaces, the name in quotes, spaces, and the type, `PRG` or `DIR`.

In the long form the number is in the unit that starts the text, `KB` or `MB`. After the type come the date and time of the
last change, the attributes as 2 hex digits and the size in bytes as 8 hex digits:

```
KB  "NAME"   PRG  2026-11-16 10:42:07 20 0000ABCD
```

A `<` after the type marks a file that is write-protected. The last line is `KB FREE.`, `MB FREE.`, `GB FREE.` or
`BLOCKS FREE.` after its number. The desktop, `claude`, `console`, `disktools`, `ftp`, `maps`, `pictures`, `share` and `sysui`
read this text themselves.

## Keys, mouse and joystick

| Entry | Address | Uses | In | Out | Veranda relies on |
|---|---|---|---|---|---|
| `GETIN` | `$FFE4` | 2 - pixel, gamekit | none | `A` character, 0 for none | Called with no file selected, so it reads the keyboard. ISO codes, below. |
| `KBDBUF_PUT` | `$FEC3` | 4 - vbasic | `A` character | none | The character joins the queue that `GETIN` reads. |
| `KBDBUF_GET_MODIFIERS` | `$FEC0` | 3 - composer | none | `A` 1 Shift, 2 Alt, 4 Ctrl, 8 the logo key | The keys held now. Right Alt is Alt and Ctrl together. |
| `KBDBUF_PEEK` | `$FEBD` | 0 - textkit | none | `X` characters in the queue, `A` the next one | |
| `KEYMAP` | `$FED2` | 0 - the desktop, through the SDK | `X Y` name, ended by 0; carry clear | carry set: no such map | The desktop asks for `PL-PL` with its Polish setting. |
| `MOUSE_CONFIG` | `$FF68` | 2 | `A` 0 off, `$FF` on with the picture that sprite 0 has; `X Y` width and height in units of 8 pixels | none | Veranda sets 127 and 63 and takes only the changes of the position. |
| `MOUSE_GET` | `$FF6B` | 1 | `X` a zero page address | there `x` and `y`, 2 bytes each; `A` 1 left, 2 right, 4 middle; `X` the wheel's steps since the last call | Called from the interrupt. |
| `JOYSTICK_GET` | `$FF56` | 0 - pixel, gamekit | `A` 0 the keyboard, 1 to 4 a pad | `A X` the buttons, 0 for pressed; `Y` 0 when it is there, else `$FF` | Joysticks 0 and 1. |

The codes of `GETIN` that Veranda knows, next to ASCII and `$A0-$FF` of the ISO set:

| Code | Key | Code | Key |
|---|---|---|---|
| `$0D` | Enter | `$1B` | Esc |
| `$14` | Backspace | `$09` | Tab |
| `$19` | Delete | `$94` | Insert |
| `$91` | Up | `$11` | Down |
| `$9D` | Left | `$1D` | Right |
| `$13` | Home | `$04` | End |
| `$82` | Page Up | `$02` | Page Down |
| `$93` | Shift and Home | `$84` | Shift and End |
| `$85` `$89` | F1, F2 | `$86` `$8A` | F3, F4 |
| `$87` `$8B` | F5, F6 | `$88` `$8C` | F7, F8 |
| `$10` `$15` | F9, F10 | `$16` `$17` | F11, F12 |
| `$03` | Stop | `$01-$1A` | Ctrl and a letter |

## Memory and clock

| Entry | Address | Uses | In | Out | Veranda relies on |
|---|---|---|---|---|---|
| `MEMTOP` | `$FF99` | 6 - console | carry set: get. Carry clear: set, `A` banks, `X Y` address | `A` the number of RAM banks, 0 for 256; `X Y` the end of low RAM, `$9F00` | The loader takes the 10 banks below this number, 11 with 128 banks and more, and 9 below them for the copy. Then it sets the number to what is left. |
| `MEMORY_CRC` | `$FEEA` | 8 | `r0` address, `r1` count | `r2` the checksum | CRC-16/IBM-3740: polynomial `$1021`, start `$FFFF`. Veranda also makes short names for long ones from it. |
| `MEMORY_FILL` | `$FEE4` | 1 | `A` byte, `r0` address, `r1` count | none | In the RAM bank that is selected. |
| `CLOCK_GET_DATE_TIME` | `$FF50` | 1 | none | `r0` year less 1900 and month, `r1` day and hour, `r2` minute and second, `r3` 0 and weekday | One byte each, the first in the low byte. |
| `CLOCK_SET_DATE_TIME` | `$FF4D` | 1 | the same | none | |
| `RDTIM` | `$FFDE` | 0 - about, pixel, gamekit, textkit | none | `A X Y` the ticks, low byte in `A` | 60 a second. |

## Screen, start and end

| Entry | Address | Uses | In | Out | Veranda relies on |
|---|---|---|---|---|---|
| `SETMSG` | `$FF90` | 1 | `A` 0 | none | `LOAD` prints nothing. |
| `CINT` | `$FF81` | 1 | none | none | The text screen as after a reset: font, palette, layers, sprites off, cleared. |
| `SCREEN` | `$FFED` | 1 | none | `X` columns, `Y` rows | |
| `PLOT` | `$FFF0` | 1 | `X` row, `Y` column; carry clear | none | |
| `RESTOR` | `$FF8A` | 1 | none | none | The vectors at `$0314-$0333` as after a reset. Only `RBOOT` calls it. |
| `ENTER_BASIC` | `$FF47` | 1 | carry clear | does not return | Here it starts the 6502DOS shell. |
| `I2C_WRITE_BYTE` | `$FEC9` | 1 | `X` device, `Y` register, `A` byte | carry set: no answer | Device `$42`, the SMC. Register 1 turns the power off, register 2 resets, both with 0. |
| `I2C_READ_BYTE` | `$FEC6` | 0 - about | `X` device, `Y` register | `A` byte; carry set: no answer | |

- The byte at `$FF80` is the ROM's version, 49 for R49. About shows it.
- `jmp ($FFFC)` resets the computer when the SMC does not answer.
- `CHROUT` to the screen gets `$0D`, text and these codes: `$0F` ISO, `$0E` upper and lower case, `$93` clear, `$90` black,
  `$81` orange, `$01` swap the two colors. Without `$0F`, letters are PETSCII.
- The loader draws its start picture in the text screen. It takes the map and the font from VERA's registers and puts 18
  characters of its own at `$80-$91` of the font.

## The three vectors

| Vector | Called | At the start | At the end |
|---|---|---|---|
| `$0314` | at each interrupt | On the stack from the top: `Y`, `X`, `A`, then what an `rti` takes | `ply`, `plx`, `pla`, `rti` |
| `$0316` | at a BRK | The same, and the frame below | Veranda does not return |
| `$032E` | at each key, down and up, in the interrupt | `A` the key number, bit 7 set for up; RAM bank 0 | `A` the key, or 0 when it is taken |

- Veranda reads the address in `$0314` and jumps to it from its own routine, with a stack frame that it builds. So a routine of
  the ROM is always there. It reads the keyboard and the mouse, counts the ticks and clears VERA's VSYNC flag.
- The crash box reads the BRK's address at the 10th and 11th byte above the stack pointer. From the top: `Y`, `X`, `A`, status,
  a return address, the ROM bank, `A`, status, the BRK's address plus 2.
- The key numbers are the ones of the SMC, which 6502DOS reads too. Veranda uses 2 to 11 for the digits, `$10` Tab, `$11-$1A`,
  `$1F-$27` and `$2E-$34` for the letters, `$50` Home, `$51` End and `$54` Down.

## The three ROM banks

Programs select these banks themselves, with the interrupt off, and call the stock addresses in them.

### Bank 4, the math

For Calculator and VeraBASIC. A number has 5 bytes. An error jumps through `$0300` with 14, 15 or 20 in `X`. The stock code
uses `$A9-$D3` and `$03CA-$03CE`.

| Use | Entries |
|---|---|
| Load and store | `CONUPK` `$FE5A`, `MOVFM` `$FE63`, `MOVMF` `$FE66` |
| Two numbers | `FSUBT` `$FE15`, `FADDT` `$FE1B`, `FMULTT` `$FE21`, `FDIVT` `$FE27`, `FPWRT` `$FE39` |
| One number | `LOG` `$FE2A`, `INT` `$FE2D`, `SQR` `$FE30`, `EXP` `$FE3C`, `COS` `$FE3F`, `SIN` `$FE42`, `TAN` `$FE45`, `ATN` `$FE48`, `ABS` `$FE4E`, `SIGN` `$FE51`, `RND` `$FE57`, `MUL10` `$FE7B`, `DIV10` `$FE7E` |
| As text | `FOUT` `$FE06` |

### Bank 6, the fonts

For 12 programs, `claude`, `edit`, `ftp`, `gemini`, `gopher`, `irc`, `notepad`, `pdf`, `term`, `vbasic`, `view` and `web`, and for
the SDK's `textkit`. They call nothing here. They read the fonts, 8 bytes a character. A full font has 2,048 bytes and starts at
a multiple of 2 KB from `$C000`. A program looks for the font it wants by the pictures of one or two characters. When it does
not find a full font, it takes the one at `$C800`. Some look for a part of a font too, the upper half of ISO-8859-16, Cyrillic or
katakana, and do without it when it is not there.

### Bank 10, the sound

For Composer, the MIDI player and Radio. The channel is in `A`. Carry set is an error.

| Entry | Address | In |
|---|---|---|
| `bas_fmvib` | `$C009` | `A` speed, `X` depth |
| `notecon_midi2fm` | `$C03C` | `X` MIDI note. Out: `X` the chip's note |
| `ym_init` | `$C063` | none |
| `ym_loadpatch` | `$C069` | `X` instrument, 0 to 161; carry set |
| `ym_playdrum` | `$C06F` | `X` drum note, 25 to 87 |
| `ym_playnote` | `$C072` | `X` note, `Y` fraction; carry clear |
| `ym_setatten` | `$C075` | `X` attenuation |
| `ym_setdrum` | `$C078` | `X` drum note |
| `ym_setnote` | `$C07B` | `X` note, `Y` fraction |
| `ym_setpan` | `$C07E` | `X` 0 to 3 |
| `ym_read` | `$C081` | `X` register; carry clear. Out: `A` the last value written to it |
| `ym_release` | `$C084` | none |

The MIDI player also has the library ZSMKit. Its source is not in `C:\dev\veranda`, so its calls are not in this table.

## What is in the way in 6502DOS

| Where | What lies there | Needed |
|---|---|---|
| ROM bank 0, `$FF69-$FF99` | the mouse code of `src/asm/mouse.s`, behind the `rts` at `$FF68` | `MOUSE_GET`, the version byte, `CINT`, `RESTOR`, `SETMSG` and `MEMTOP` lie in it, and `MOUSE_CONFIG` needs 3 bytes. The code moves to `CODE`. |
| ROM bank 0, `$FFB7` | a `jmp` to three instructions by which x16emu finds its status byte | `READST` keeps this form and this byte. |
| ROM bank 0, `$FFCF` and `$FFD2` | jumps to `con_in` and `con_out` | They look at the selected file first. |
| RAM, `$0310-$033C` | the gate between the ROM banks | It moves, for the three vectors. |
| RAM bank 0, `$ADC0-$AEFF` | the open files of the FAT32 library, from `$AD00` | The stock sound code of R49 keeps its variables there. One of the two moves. |
| ROM bank 4 | the shell | The math goes there. |
| ROM bank 6 | XBASE | The fonts go there. |

ROM bank 10 is not in the image yet. All other entries of this file lie in bytes of bank 0 that are free.

Trap: x16emu takes over `MACPTR` and `MCIOUT` at their stock addresses while it serves a PC folder with `-fsroot`. It then reads
and writes the file that it has selected itself. With a card image it leaves them alone.

## What 6502DOS has for each group

| Group | 6502DOS calls |
|---|---|
| Files | `open`, `create`, `close`, `read`, `write`, `seek` |
| Commands | `chdir`, `mkdir`, `rmdir`, `delete`, `rename` |
| Listings | `findfirst`, `findnext`, `getcwd`, `diskfree` |
| Keys | `con_getkey`, `con_status`, and the ring that the interrupt fills |
| Mouse | functions `mouse` and `mouseget` of `vera` |
| Clock | `getdate`, `gettime`, `setdate`, `settime`, `ticks` |
| Cursor and end | `con_cursor`, `exit`. `CINT` can use `screen_init` of `src/asm/screen.s`, which is not a call |
| SMC | the I2C routines in `src/asm/i2c.s`, which are not calls |
| None | the checksum, the fill, `MEMTOP`, the joystick, the key maps, the ISO font, the card's new name |

## Entries that can start small

| Entry | Smallest form | What happens |
|---|---|---|
| `MACPTR`, `MCIOUT` | carry set | Veranda moves each byte with `CHRIN` and `CHROUT`. It is slower. |
| `SETMSG` | `rts` | Nothing is lost, as 6502DOS prints nothing in `LOAD`. |
| `KEYMAP` | carry set | The US layout stays. |
| `RESTOR` | `rts` | Only the start of a Veranda kept in memory calls it. |
| `JOYSTICK_GET` | `Y` `$FF`, `A` and `X` `$FF` | Games take the typed keys. |
| `I2C_READ_BYTE` | carry set | About shows no SMC version. |
