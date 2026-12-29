# The X16 online

This is the plan for X16 programs that use the network. Step 1 is built. It passes `tools/qemunet.py` in QEMU, and its test on the Pi 4 over Wi-Fi. Step 2 is built. The Gopher browser of x16net passes with it, and so do Veranda's Term, Gopher, Chat and FTP. Step 3 is built. The Gopher browser and Veranda's Term, Gopher, Chat and FTP pass with it on the Pi 4 over Wi-Fi. Files over the network, from the
boot menu, are PLAN phase 10a.

**Read** marks a fact from source code. **Page** marks a claim from a web page. The rest is a conclusion.

## What x16net is

`github.com/retrodores/x16net`, MIT, version 0.2.1 of 2026-12-06.

- It is a library for X16 programs, 1,432 bytes, loaded at `$8000`. It opens one TCP connection at a time. It has
  bindings for Prog8 and a jump table for other languages. **Read.**
- It is not a web browser. It has no HTTP, no TLS and no UDP. A Gopher browser comes with it as a demo. **Read.**
- It drives the TexElec Serial & ESP32 Network Card. It writes the card's UART at `$9FE0` and sends modem commands
  such as `ATQ1D"host:port"`. The card's ESP32 does TCP/IP and DNS. **Read.**
- It needs that card. The PC build has one with `-serialcard`, and the Pi has one with `network=on`.
- Its README says that the new builds are tested in an emulator, and that a test on a real card is pending.

## The cards

| Card | How a program uses it | Programs |
|---|---|---|
| TexElec Serial & ESP32 | Two UARTs of the TL16C2550 kind, at `$9FE0` (network) and `$9FE8` (RS-232). The ESP32 runs the modem firmware Zimodem. | x16net and its Gopher browser; ROMTERM; BASTERM; Veranda Term. **Page**, but for x16net. |
| Calypso | A second device on VERA's SPI, through its driver `NET.BIN`. Four TCP connections. | Programs for `NET.BIN`; an x16net Gopher build. |

The TexElec card has the most programs.

## Veranda's programs

Veranda 1.1.1 is on `build/VERANDA.IMG`. Its network programs drive the TexElec card.

| Programs | On the card of option A |
|---|---|
| Term, Veranda FTP, Veranda Gopher, Veranda Chat | They use plain TCP. **Read.** They need the change for `&M` and `&D` below. |
| Veranda Web | `http` pages only, with the same change. `https` needs TLS. **Read.** |
| Veranda Gemini, Maps, Ask, Claude with an API key, Update from GitHub, the FujiNet games | They need TLS, which step 2 leaves out. **Page.** |
| Veranda File Share, the MP3 and chip-music stations of Veranda Radio | They need the firmware Veranda Zimodem, with its commands `AT+VFILE`, `AT+VMP3` and `AT+VCHIP`. The fork's card answers `ERROR` to them. **Read.** |

Veranda's network library `sdk/lib/vrnet.c` and Term's Connect both set the modem up with `ATE0V1X1Q0&M&D`. The fork's `netcard.c`
of commit `11da01f` knows no `&M` and no `&D`, and answers `ERROR`. The library then reports a fault, and Term reports that no
modem is there. **Read.** In Zimodem the two commands clear a mask and a list of delimiters. The fork's card has neither.

## Emulators that have the card

| Where | What | Licence |
|---|---|---|
| `github.com/oodler577/x16-emulator`, branch `serial-network` | `src/netcard.c`, 971 lines, holds both UARTs and the modem. It reaches the network only through `src/net_socket.h`, 17 functions. `src/calypso.c`, 211 lines, uses the same functions. The x16net README names this fork. **Read.** | BSD 2-clause |
| `github.com/X16Community/x16-emulator`, pull request 386, open since 2026-05-13 | Both UARTs, and Zimodem as a library, `libximodem`. 3,883 lines added in 16 files. **Page.** | BSD, MIT and Apache 2.0 |
| x16emu R49, `src/midi.c` | The same kind of UART, for the MIDI card. It has no modem, its carrier line is always off, and its crystal is 16 MHz, not 14.7456 MHz. This project leaves the file out. **Read.** | BSD 2-clause |

## The options

| | Option | Runs | Work | Against it |
|---|---|---|---|---|
| A | Copy `netcard.c` from the fork into `core/`. Write its socket functions over Circle for the Pi and over Winsock for the PC. | All programs for the TexElec card | Medium | The fork is a month old and has one author. A fix there has to be merged by hand. |
| B | Build the card from upstream's `midi.c`, and write a small modem. | The same programs, as far as the modem's commands go | Medium to large | It repeats work that A copies. |
| C | Wait for pull request 386, then take it with the next upstream release. | The same programs. Its modem comes from Zimodem's own code. | Small now, unknown later | It can stay open. `libximodem` still needs a port to Circle. |
| D | Emulate Calypso with the fork's `calypso.c`. | Programs for `NET.BIN` | Small after A, medium alone | Few programs. |
| E | No card. Use the network for the Pi only: set the X16's clock from an NTP server. | No X16 program goes online | Small | It does not do what x16net is for. |

The pick is A. Step 1 below is the same for A to E, and D and E can follow A.

## The steps of option A

1. **The network next to a running X16.** `network=on` in `x16bm.txt` starts the Wi-Fi or the Ethernet port before
   the core. Circle's scheduler and its network tasks run on core 3, in `host/circle/online.cpp`. Measure `cpu`, `stall`,
   `rest`, `gaps` and the temperature on a `TIMING=1` kernel while `MUSIC` plays: with the network off, on, and while
   `tools/netload.py` sends data. This is the go or no-go. The Pi 4 passes over Wi-Fi: `docs/HANDOFF.md` has the numbers.
2. **The card on the PC.** `core/netcard.c` is the fork's file, with one marked change: the card accepts `&M` and `&D` without a
   number and does nothing. Its hooks are in `main.c` and `memory.c`. `-serialcard` puts the card at `$9FE0`, and it is off without that
   option. `host/sdl/net_socket.c` has the socket functions for the PC, for TCP over IPv4 only. Test with the x16net Gopher browser, then with Term, Veranda Gopher, Veranda Chat and
   Veranda FTP.
3. **The card on the Pi.** `host/circle/net_socket.cpp` has the same functions over Circle's `CSocket`. `network=on` puts the card at `$9FE0`.
   A release with it needs the fork's notice in its folder `licenses`. The card runs on core 0 and the sockets on
   core 3, so a ring buffer in each direction goes between them. Each `Connect` runs in a Circle task of
   its own, because it waits. Test in QEMU with a kernel as
   `tools/qemunet.py build` makes it, then on the Pi 4 over Wi-Fi.
4. **Programs.** The Gopher browser and Veranda's four plain TCP programs work on the Pi 4. Try Veranda Web with an `http` page, and
   ROMTERM. A terminal or a file fetch for 6502DOS is a separate
   project in `C:\dev\6502DOS`.
5. **Extras, each on the user's word.** Calypso; TLS through circle-stdlib's `--opt-tls`. The clock is built: a task in
   `host/circle/online.cpp` asks `pool.ntp.org` once, after the Pi gets its address, and asks again every 60 s until it has an
   answer. `ClockPoll` sets the X16's clock from it. The card answers `ATI7` with the time, as Zimodem does.

Done when: the Gopher browser shows a page on the Pi 4, and `MUSIC` plays with `gaps` at 0 while the network is on.

## What decides it

- Circle's scheduler works on one core only. Its `doc/multicore.txt` says that this should be core 0. With the settings of this
  build, the only other call into it while the X16 runs is `fclose` on core 0, and `online.cpp` stops that one. **Read.**
- Core 3 has no other work. The Wi-Fi driver hands its turn on in a loop for each transfer and waits up to milliseconds at a time.
  On core 0, one turn a frame would take many frames for one packet. **Read.**
- All interrupts go to core 0, the network's too. How many there are and how long they take is not measured.
- Core 0 has about 4.5 ms free in a frame of 16.7 ms while `MUSIC` plays at 8 MHz. On the Pi 4 it has 4.9 ms while 523 KB/s arrive
  over Wi-Fi, with `stall` at 0.0 and `gaps` at 0.
- A UART at 115,200 baud moves 192 bytes a frame, and Circle's TCP window is about 14,600 bytes. **Read.**
- Circle's TCP timers run in an interrupt on core 0. A connection that core 3 closes in that moment is a risk of a crash that one
  core does not have. **Read.** 11,111 short connections in QEMU gave no crash. The Pi refused 4,723 of them, because others waited.
- Circle's `CSocket::Accept` returns 0 for a connection that the other side has closed by then, and never closes it. The
  connection stays in memory. It concerns only a program that takes calls from outside. **Read.** The records of the frames in QEMU show
  such connections without an end from the Pi.
- Circle acknowledges all that arrives and does not shrink its TCP window. Data that the X16 has not read yet waits in the Pi's memory,
  without a limit. After a hangup, Circle takes data from the other side for up to 60 s more. **Read.**
- Circle's asserts are on, and a failed one stops the Pi. `CDNSClient::Resolve` has one that fails on an answer of 512 bytes or more
  from the name server. 512 bytes is the most that such an answer can have over UDP without an extension that Circle does not ask for. **Read.**
- Each lookup of a name takes at least 1 s, because `CDNSClient::Resolve` sleeps that long before it looks for the answer. **Read.**
- The emulated card adds a call for each X16 instruction. While no program has written to the card, the call
  returns early. With Veranda's Term connected, the Pi 4 holds 100% and has 3.5 ms free in a frame.
- Starting the network makes firmware calls. It must end before the X16's first frame, by the trap in
  `host/circle/kernel.h`. Joining the Wi-Fi takes time; the X16 must not wait for it.

## Safety

- On the Pi, the network is off without `network=on`, and the X16 has no card. On the PC, the card is there only with `-serialcard`.
- The card takes no calls from outside: `net_socket_open` refuses `NET_LISTEN`, so `ATA` with a port gets `ERROR`.
- The Wi-Fi password stays in `wpa_supplicant.conf` on the Pi's card. The X16 sees only its own card image, so no X16
  program can read it. The modem's Wi-Fi commands change nothing.
- Any X16 program can then reach any address that the Pi can reach, the home network too.
- Telnet, Gopher and HTTP are not encrypted. Type no password that matters into them.
- `ATA`, which waits for calls from outside, stays out of the first version. It needs a way around the fault in `Accept` above.

## Not known

- The forum thread `cx16forum.com/forum/viewtopic.php?t=9250` refuses automated reading. Nothing here comes from it.
- Only x16net and the setup commands of Veranda's network library are checked against the source of the fork's card.
- Whether 6502DOS leaves `$8000` to `$9EFF` free for `x16net.bin` is not checked.
