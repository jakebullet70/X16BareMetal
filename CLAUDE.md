# Working in this repo

X16BareMetal is a port of the Commander X16 emulator, x16emu, to the Raspberry Pi with no
operating system under it. The Pi boots straight into the emulated X16. The model is BMC64, which
does the same for VICE. The plan and the order of work are in `docs/PLAN.md`. The current state is
in `docs/HANDOFF.md`; read it first.

The first payload is 6502DOS, the ROM in `payload/`. Its source is the sibling folder
`C:\dev\6502DOS`. This folder does not build it.

## Upstreams

| Upstream | Where | Licence | Use |
|---|---|---|---|
| x16-emulator | `github.com/X16Community/x16-emulator` | BSD 2-clause | The emulator core. Its files are copied in and changed. |
| Circle | `github.com/rsta2/circle` | GPL-3.0 | The bare metal library: boot, USB, video, sound, SD, timers, cores. |
| circle-stdlib | `github.com/smuehlst/circle-stdlib` | GPL-3.0 | Circle with newlib, for the C library the core needs. |
| BMC64 | `github.com/randyrossi/bmc64` | GPL-3.0 | The model. Take ideas and, where it fits, glue code. |

`C:\dev\CmdrX16\X16RasPiEmulation` is the user's Linux appliance for the same goal: DietPi and
x16emu R49 on the Pi 4, MIT licence, shipped. PLAN section 7 lists what it measured and what
carries over. Read its `DOC/08-display-fixes.md` before any display work.

The result ships under GPL-3.0. Every file taken from x16-emulator keeps its copyright notice.

## Standing orders

- One small change per step. After each code step, run a build, timed and in the background, then
  update the resume entry in `docs/HANDOFF.md`. The user runs the tests and reports.
- Record each build time as the next baseline. A build well past its baseline is locked: stop it
  and say so.
- Run no test unless asked.
- Kill an emulator by its PID only, never by image name.
- No `git init` until the user says so.
- Commit locally only on the word "commit". The user does every push.
- Make no release until the user says to.
- Bash heredocs with complex quoting fail. Use Write/Edit, or a Python script in the scratchpad.
- Explain new syntax to the user with an example.
- Do only what is asked. Propose extras; do not build them.
- The user's name, email address and project details never go to an outside service.

## Tools

| Tool | Where |
|---|---|
| x16emu R49, the PC reference | `C:\8bitProgramming\x16emu\x16emu.exe` |
| make 4.4.1 | `C:\8bitProgramming\make-4.4.1`, on PATH |
| Python | `/c/Users/Admin/AppData/Local/Programs/Python/Python313/python.exe`; `python` is not on PATH. Open files with `encoding='utf-8'`. |
| ARM GCC | Arm GNU toolchain 15.2.Rel1 `aarch64-none-elf`, in `C:\8bitProgramming\arm-gnu-toolchain-15.2.rel1-aarch64-none-elf`. Its `bin` is on the user PATH. |
| MSYS2 | `C:\8bitProgramming\msys64`, not on PATH. The PC build of x16emu runs in its MINGW64 shell: `MSYSTEM=MINGW64`, then `C:\8bitProgramming\msys64\usr\bin\bash.exe -lc "..."`. |
| QEMU 11.0.91 | `C:\Program Files\qemu`. The machine `raspi3b` runs Circle built with `--qemu`. |

## Compact

Remind the user to `/compact` after every step.

## Prose

Docs and comments follow `.claude/agents/doc-style.md`: flat reference prose, one fact a
sentence, no history, no justification, never invent a detail. That file names UXCBASIC's
folders; its rules of voice apply here as they stand.

Four kinds of comment earn a place: the contract on a callable routine, a trap that will cost an
hour, a checklist of what else to change, and a signpost in a long routine.

Spell it "color". Command switches use `-`.

## Code

- Keep each change to an x16-emulator file small and marked, so a new upstream release merges by
  hand in little time.
- Host code, the code that touches SDL or Circle, stays out of the core files. It goes behind
  `host.h` (PLAN phase 1).
- Run time counts. The emulator must hold 100% speed on the target Pi.

## Reply style

The user runs `/caveman ultra`, so replies are terse. Code, comments, docs and memory are normal
prose.
