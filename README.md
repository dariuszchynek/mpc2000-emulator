# MPC2000 Classic Emulator

![MPC2000 Classic emulator running on macOS](docs/images/emulator.png)

An experimental desktop emulator for the MPC2000 Classic, built as a dedicated
MAME target. It executes the original V53 instructions and displays the LCD
pixels produced by the guest operating system. The panel provides mouse and
keyboard controls, 16 pads and a Note Variation fader.

**No operating system, ROM, disk image, sample library or firmware modification
is included.** You must supply your own supported OS files. This is an
independent project, not an official Akai product.

The current target is a diagnostic prototype, not a complete hardware emulator.
It bypasses the boot ROM with a documented EXE handoff. Audio is disabled;
SCSI, sampling and hardware-accurate timing are not verified. See
[current status](docs/STATUS.md) and [architecture](docs/ARCHITECTURE.md).

## Build on macOS

Prerequisites: Xcode command-line tools with Apple clang/make, Python 3.9 or
newer, and SDL2. The development build has been exercised on Apple Silicon.
A clean-checkout release build has not been validated.

Install missing prerequisites yourself, then run from this directory:

```bash
# If needed: xcode-select --install
# If using Homebrew: brew install sdl2
python3 tools/fetch_mame.py
SDL_INSTALL_ROOT="$(brew --prefix sdl2)" bash build_macos.sh
```

The fetch script downloads **MAME source only**, pinned by commit and SHA-256
in `mame.lock.json`. It does not download firmware. An offline alternative is
`python3 tools/fetch_mame.py --archive /path/to/the/pinned-mame.tar.gz`.
Build output is `build/bin/mpc2000cdiag`; dependencies stay in ignored `vendor/`.
The project needs several GB of working space once MAME is downloaded/built.

SDL2 is found with `brew --prefix sdl2`, or set `SDL_INSTALL_ROOT` explicitly.
`JOBS=4 bash build_macos.sh` changes build parallelism. The source build is
self-contained apart from the documented open-source and platform dependencies.

## Launch on macOS or Windows

This build accepts the unmodified **MPC2000.EXE from OS 1.72**, plus a matching
boot disk image containing **MPC2000.SYS** and the normal disk files. A loose SYS
file alone is insufficient. EXE extraction/disk conversion is not provided here.

See [firmware requirements and identity](docs/FIRMWARE.md). No firmware is
included or downloaded. Obtain files you are entitled to use independently.

**Prepare the emulator binary first** using the build instructions in this README.
The launch scripts do not install dependencies or compile the emulator.
Python 3.9+ is required on either platform. On Windows use the standard Python
installation with Tcl/Tk for the file picker; `py -3` or `python` must be available.

| Action | macOS | Windows |
| --- | --- | --- |
| Start with detected or saved files | `Launch Emulator.command` | `Launch Emulator.cmd` |
| Choose replacement system files and start | `Choose System and Launch.command` | `Choose System and Launch.cmd` |

### Put your files in the system folder

Place your own files next to [system/README.md](system/README.md):

```text
system/
  MPC2000.EXE
  MPC2000.hfe     # OR MPC2000.img, not both
```

Double-click **Launch Emulator** for your platform. Names are case-insensitive.
The default order is: files in `system/`, existing remembered paths, then file
pickers for missing required inputs. An incomplete Classic pair in `system/`
prompts for the missing file instead of silently borrowing one from saved paths.
A file with the right name but an unsupported identity is rejected.

Only `system/README.md` is public; all media in `system/` is ignored by Git.
The launcher never copies your originals into the public source files.
Paths chosen during a normal double-click launch are remembered in ignored
`config.local.json`. Use **Choose System and Launch** to bypass auto-detection
for that launch. Remove files from `system/` if you want remembered paths to take
precedence on subsequent normal launches.

### Use explicit paths or another folder

From a terminal in this project:

```bash
# macOS
python3 run.py --exe "/path/to/MPC2000.EXE" --disk "/path/to/boot.hfe" --remember
python3 run.py --system-dir "/path/to/my-system-folder" --remember
python3 run.py --choose --remember
```

```bat
rem Windows Command Prompt
py -3 run.py --exe "D:\My MPC files\MPC2000.EXE" --disk "D:\My MPC files\boot.hfe" --remember
py -3 run.py --system-dir "D:\My MPC files" --remember
py -3 run.py --choose --remember
```

A custom folder must contain the same standard filenames shown above.
Explicit file paths may use any names; content validation still applies.
Use quoted paths when they contain spaces. The same options can be passed to
`Launch Emulator.command` / `Launch Emulator.cmd`.

Floppies must be HFE v1 or raw 1.44 MB IMG. The launcher validates the container,
not the filesystem or compatibility of its contents.
Each launch creates a private `run/session-*/` with copies of the input files.
Originals remain unchanged; guest disk saves stay in `media/boot.hfe` or
`.img` within that session. To continue from disk changes, select that saved
image explicitly next time. CPU/RAM state is not restored between processes.

`--check` validates media and reports binary presence without running MAME;
it also works before compilation. `--prepare-only` creates session copies and
prints the command without executing it. `--binary` selects a compatible
custom SDL build; a stock MAME executable does not contain this project's target.
`--debug` enables private debugger/log output. After MAME's prototype warning,
press a key and allow the guest to boot. **Audio remains disabled.**

## Windows build requirements

The Windows launch scripts and file picker are implemented, but **Windows
compilation and runtime have not been verified on a Windows host**.
They require the dedicated **SDL** target at `build/bin/mpc2000cdiag.exe`, plus its
matching runtime DLLs alongside it or on `PATH`. A macOS executable cannot be
used on Windows. No prebuilt Windows binary is included.

Follow the [upstream Windows build setup](https://docs.mamedev.org/initialsetup/compilingmame.html#microsoft-windows)
for an MSYS2 toolchain with Python, make and SDL2/SDL2_ttf. From that toolchain's
shell, the project-specific recipe is:

```bash
python3 tools/fetch_mame.py
python3 tools/integrate_mame.py
make -C vendor/mame -j4 SUBTARGET=mpc2000cdiag \
  SOURCES=src/mame/akai/mpc2000cdiag.cpp OSD=sdl USE_LIBSDL=1 \
  USE_QTDEBUG=0 NO_USE_PORTAUDIO=1 NO_USE_MIDI=1 NOWERROR=1 IGNORE_GIT=1
mkdir -p build/bin
cp vendor/mame/sdlmpc2000cdiag.exe build/bin/mpc2000cdiag.exe
```

The pinned archive contains symbolic links; native Windows Python may require
Developer Mode or permission to create them when fetching it. Keep the MSYS2
runtime DLL directory on `PATH`, or provide the matching dependencies beside
the executable. These are build instructions, not a claim of a Windows release.

## Controls and panel

[All keyboard shortcuts](docs/CONTROLS.md) are documented separately.
F1–F6, numbers, Shift, Return and arrow keys follow the panel. M opens MAIN,
H opens WINDOW, and `-` / `=` operate the data wheel. Pads use four QWERTY
rows; the fader supports mouse input and `[`, `]`, `L`.

The panel is custom vector artwork with flat controls, no AKAI logo and no
photograph. It ships as SVG/MAME layout files, so starting or building the
emulator does not require regenerating graphics. Optional regeneration on
macOS: `python3 panel/make_panel_layout.py`. The generator uses CoreText;
the checked-in SVG files contain rendered text outlines, not font files.

## Repository layout

| Path | Purpose |
| --- | --- |
| `src/mpc2000cdiag.cpp` | Classic machine, diagnostic loader, LCD and panel protocol |
| `panel/` | Artwork generator and input callbacks |
| `artwork/mpc2000cdiag/` | Ready-to-use panel assets |
| `tools/` | Pinned source fetch, integration, firmware staging and public-file audit |
| `mame.lock.json` | Exact upstream source identity |
| `docs/` | Controls, firmware contract, architecture and limitations |
| `PUBLIC_FILES.txt` | Explicit list of files intended for publication |

## Contributing and licensing

Read [CONTRIBUTING.md](CONTRIBUTING.md).
Before publishing changes, run `python3 tools/audit_public.py`. It checks the
public file list and rejects unexpected files, unapproved binary payloads and
private home-directory paths. Never commit runtime directories, firmware or RAM dumps;
the latter may contain a complete copy of the operating system.

Project-authored source and artwork use [BSD-3-Clause](LICENSE). The driver
and SDL patch retain their upstream BSD attributions. MAME as a whole is
GPL-2.0; a built emulator includes code governed by MAME and its third-party
licenses. See [THIRD_PARTY.md](THIRD_PARTY.md) before distributing binaries.
The source archive and firmware are deliberately not part of this repository.


## What can be published?

The intended source distribution is listed in `PUBLIC_FILES.txt`. It includes
project code, launchers, custom panel artwork, documentation, license notices
and the reviewed screenshot used in this README. The screenshot illustrates
the guest UI; it does not grant rights to redistribute the underlying firmware.

MAME-derived source retains its upstream BSD notices. MAME as a whole is
GPL-2.0 under the pinned `COPYING`; SDL2 uses the zlib license. These dependencies
do not prohibit a public source repository when their conditions are followed.
A compiled emulator must be distributed with the required notices and an
appropriate way to obtain its complete corresponding source, including our
modifications and build scripts. This project's BSD license alone does not
license the combined binary. See [THIRD_PARTY.md](THIRD_PARTY.md).

**Do not publish** AKAI OS/ROM/EXE/SYS files, disk images, third-party sample
libraries, private modifications, session media, RAM dumps, private logs or
`config.local.json`. Owning hardware or finding a download does not establish
permission to redistribute its software. `vendor/`, `build/`, `run/`, `local/`
and user media are excluded; do not upload a ZIP of the entire working folder.
No reference photograph, service manual or font file is included. Product names
and guest UI remain subject to their owners' rights; this project is independent.

Before publishing, run `python3 tools/audit_public.py`. For a source export made
only from `PUBLIC_FILES.txt`, run the audit with `--strict`. The audit detects
unexpected files, private paths, credential patterns, conversation residue and
binary payloads. The README image is hash-pinned and contains no textual or EXIF
metadata. Automated checks supplement manual review; they are not legal clearance.
