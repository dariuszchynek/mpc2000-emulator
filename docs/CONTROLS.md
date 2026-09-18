# Panel controls

Focus the emulator window. On some Mac keyboards F1–F12 also require Fn.
Shortcuts refer to physical QWERTY key positions. MAME UI shortcuts start
disabled; Scroll Lock toggles them and should be left alone during normal use.

| Panel | Keyboard |
| --- | --- |
| F1–F6 | F1–F6 |
| MAIN SCREEN | M / Home |
| OPEN WINDOW | H / End |
| Digits / ENTER | Main digits or numpad / Return or keypad Enter |
| Cursors | Arrow keys |
| SHIFT | Either Shift; mouse click toggles a latch |
| Data wheel − / + | `-` / `=` or numpad `-` / `+`; mouse left/right half |
| PAD BANK | N / F7 |
| FULL LEVEL / 16 LEVELS | Comma / period, or F8 / F9 |
| AFTER | O |
| TAP TEMPO / NOTE REPEAT | B |
| UNDO / REDO | Forward Delete; Fn + Backspace on a Mac |
| ERASE | Backslash |
| STEP previous / next | Semicolon / apostrophe |
| BAR previous / next | Page Up / Page Down |
| GO TO | G |
| REC / OVER DUB | J / K or F10 / F11 |
| STOP / PLAY / PLAY START | Backspace / Space / P (also F12) |
| Fader down / up | `[` / `]`; hold to repeat |
| Fader minimum / maximum | Ctrl + `[` / Ctrl + `]` |
| Fader center | L |

Shift + 1–9 opens SONG, MISC, LOAD, SAMPLE, TRIM, PROGRAM, MIXER, OTHER and
MIDI/SYNC respectively. SAMPLE currently has a known hang.

| Pad row, top to bottom | Keys |
| --- | --- |
| 13 / 14 / 15 / 16 | T / Y / U / I |
| 9 / 10 / 11 / 12 | Q / W / E / R |
| 5 / 6 / 7 / 8 | A / S / D / F |
| 1 / 2 / 3 / 4 | Z / X / C / V |

Mouse clicks send pad press/release with fixed velocity, not physical pressure.
Right-click REC, OVER DUB, ERASE, TAP TEMPO or GO TO to latch/release them for
mouse-only combinations. Normal left clicks are momentary. On the keyboard,
hold J + Space for REC + PLAY, or K + Space for OVER DUB + PLAY.

The fader supports click/drag over its track. Its 100-position host adjuster is
mapped to guest values 0–127. The numerical readout shows the sent value; it is
not a measurement of audio. MAIN VOLUME and REC GAIN are currently decorative.
