# Your own system files

Place `MPC2000.EXE` (stock OS 1.72) and **one** matching boot image named
`MPC2000.hfe` (HFE v1) or `MPC2000.img` (raw 1.44 MB) in this folder, then double-click
**Launch Emulator.command** on macOS or **Launch Emulator.cmd** on Windows.
Filenames are matched without regard to case. The disk image must contain `MPC2000.SYS` and its normal boot files. A loose SYS file is insufficient.

No system files are included or downloaded. Renaming an incompatible file does
not make it compatible; the original identity checks still apply.
The launcher uses private session copies and leaves your originals unchanged.

Everything in this folder except this README is ignored by Git. Do not force-add
system files, disks or samples. See the main [README](../README.md) for the file
picker, command-line paths, other folders and platform build requirements.
