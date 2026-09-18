# User-supplied operating system

This repository provides no OS, ROMs or disk images and does not download them.
The current diagnostic entry point is tied to an inspected, unmodified
MPC2000 Classic OS 1.72 EXE:

| Property | Value |
| --- | --- |
| File | `MPC2000.EXE` |
| Bytes | 196404 |
| SHA-256 | `7f9bd6ab314a8ebd9f20954b85583aac3a6a4697c2568d55642deffca4b49de5` |
| CRC32 | `039465a3` |
| MZ header | `0xE00` bytes |
| Entry | `C000:0215`, without applying MZ relocations to EXE |

Provide this EXE from your own media and a matching boot floppy containing
`MPC2000.SYS` and the usual disk files. The host launcher checks the EXE's
identity and the image container. It **does not inspect the disk's filesystem
or prove that its SYS matches the EXE**. The guest OS loads SYS through the
emulated floppy controller. There is no SYS injection or host filesystem shim.

The launcher currently accepts HFE v1 (`HXCPICFE`) and raw 1.44 MB IMG images.
The original development path used HFE; raw IMG is supported by the configured
MAME format handler but has not received the same end-to-end validation.
Other OS versions and HFE v3 are not supported by the launcher.

EXE extraction is not provided here. Use your own floppy tools to obtain the
file; the project does not need a bundled copy of an external extraction utility.
ROMs are not required by this diagnostic path because the boot/panel processors'
ROM code is not executed. That is a limitation, not full boot emulation.

Local inputs, configuration, session copies and any debug evidence belong
outside version control. No firmware-bearing artifacts should be attached to
issues or included in a source release.
