# Project status

The macOS Apple Silicon development build boots the supported OS 1.72 EXE to
the guest MAIN screen using an external boot floppy. Program editing, floppy
save/reload, panel input and LCD status overlays have been exercised in
development. These checks do not cover every OS feature or establish full
compatibility with an unmodified stock SYS image.

## Limitations

- Boot ROM execution is replaced by a diagnostic EXE handoff; the panel MCU is
  approximated with serial messages.
- Audio is disabled. Sampling, playback, polyphony and sonic accuracy are unverified.
- The SAMPLE screen can stop responding.
- SCSI is modeled with an empty bus and no connected virtual disks.
- Save states, full reset and pressure-sensitive pads are unsupported.
- MAIN VOLUME, REC GAIN and panel LED markings are decorative. Button tint
  indicates host input, not guest recording status.
- CPU/device timing and behavior on physical hardware are unverified.
- The loader accepts only the documented stock EXE identity.

## Platform coverage

macOS Apple Silicon has development-build runtime coverage. A clean-checkout
release build, Intel macOS, Windows and Linux have not been verified.
Windows launch scripts and the file picker are provided, but their operation
requires validation on Windows with the dedicated SDL executable.

The source audit, syntax checks and synthetic host-side tests are independent
of guest execution. Passing them does not establish emulator compatibility.
