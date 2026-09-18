# Architecture

`mpc2000cdiag` is an additional target in the pinned MAME source tree. It uses
MAME's V53A CPU, floppy controller/format handlers, LCD machinery and related
devices. The standalone repository supplies the driver and integration tools;
it does not fork or vendor the entire MAME source distribution.

## Diagnostic handoff

The driver accepts the recognized user-supplied EXE, strips its MZ header and
stages it at `C000:0000`, then begins at `C000:0215`. EXE relocations are not
applied, matching the observed native reload path. The first MiB is temporary
diagnostic RAM, not a claim about the board's reset-time memory map.

A 64-entry identity page table and CPU register state replace the unobserved
boot-ROM setup. Forty-eight provisional handoff bytes are read from the external
EXE at runtime, not embedded in this repository. The original guest code then
initializes its devices and reads SYS from the virtual floppy.

## Panel and display

The host maps buttons, pads and fader input to serial messages at 31250 baud.
The guest's own interrupt handler and input decoder process them. The panel
MCU ROM itself is not emulated. The LCD shows guest-generated pixels, embedded
in custom SVG/MAME artwork. No host code substitutes a successful guest UI.

The SDL input patch retains very short key presses for at least 30 ms, so a
down/up pair received in one host event batch remains observable. It modifies
the host input backend, not CPU timing or firmware. The patch is identity-gated
against the pinned upstream source and can be applied idempotently.

## Build boundaries

`tools/fetch_mame.py` verifies the source archive before extraction.
`tools/integrate_mame.py` adds the Classic driver and applies the SDL patch.
`build_macos.sh` compiles the dedicated target and copies the executable to
`build/bin/`. Artwork is loaded externally and needs no rebuild of MAME.

The underlying make target is `SUBTARGET=mpc2000cdiag` with
`SOURCES=src/mame/akai/mpc2000cdiag.cpp` and SDL2. Linux/Windows build wrappers
and packaging are unverified for this target. Windows launch scripts require
a separately built SDL executable.

`run.py` resolves only this checkout and explicit user paths. It validates the
EXE, copies media into a fresh private session, supplies panel/artwork paths,
then executes the emulator. Runtime directories and personal configuration are
ignored.
