# NEXFOOT RC-5 Controller

Unofficial firmware that turns a **LIVTRA Nexfoot** into a foot controller for the
**BOSS RC-5 Loop Station**, over MIDI.

Also for the Nexfoot: [NEXFOOT 8-Step Controller](https://swampguitargear.github.io/NEXFOOT_8StepController/) for the
Electro-Harmonix 8-Step Program, and [NEXFOOT MMP](https://swampguitargear.github.io/NEXFOOT_MMP/) for the
Fender Mustang Micro Plus.

> **Unofficial, and not tried on a real RC-5 yet.** It follows BOSS's published MIDI information and
> users' reports. You install it at your own risk.

![Memory 27 on a two-digit red display](site/screen-memory.png)

## Set up

1. Connect the Nexfoot's **MIDI OUT** to the RC-5's **MIDI IN** with a 3.5 mm **TRS type A** MIDI cable.
   Both start on MIDI channel 1.
2. On the RC-5, open **SETUP > CONTROL** and assign these once. They are all OFF from the factory;
   only the memories work without them. Names can differ a little between RC-5 versions.

| RC-5 setting | Choose |
| --- | --- |
| CC#80 FUNC | TRK PLY/STP |
| CC#81 FUNC | TRK CLEAR |
| CC#82 FUNC | TRK UND/RED |
| CC#83 FUNC | RHYTHM P/S |
| CC#84 FUNC | TAP TEMPO |
| CC#85 FUNC | TRK LEVEL1 |
| CC#86 FUNC | RHYTHM LEV1 |
| CC#87 FUNC | PATTERN |

## Use

The pedal starts in RC-5 mode and sends nothing until you press a switch.

| Control | Press | Hold |
| --- | --- | --- |
| A | memory down | 10 down |
| B | memory up | 10 up |
| C | undo / redo | clear the loop: **A** clears, **B** cancels |
| D | record, play or stop the loop, on every screen | |
| Knob 1 | turn to choose a memory, then **A** loads it, **B** goes back | |
| Knobs 2, 3, 4 | turn for loop level, rhythm level, rhythm pattern | |
| Expression pedal | loop level | |
| **A + B together** | Controls: **A** rhythm start / stop, **B** tap tempo, **C** back | |
| EDIT | MIDI channel: A, B or knob 1 changes it, EDIT saves | 3 seconds: the normal Nexfoot modes |

![Memory, loop level, rhythm level and pattern](site/screen-controls.png) ![Clear question](site/screen-clear.png)

### Good to know

- **Overdub stays on the RC-5's own pedal.** Its MIDI functions don't include overdub.
- Memories run from 1 to 99 and wrap around.
- Amber digits are not loaded yet. A chosen memory is dropped after 8 seconds.
- **SENT** means the pedal sent it. The pedal doesn't read the RC-5, so changes made there are not shown.
- After loading a memory, the first turn of a level knob starts from the middle and the pattern from the
  first, so the sound can jump. `--` means the pedal hasn't sent that value yet.
- Some pattern numbers aren't used by the RC-5.
  [Roland lists them](https://support.roland.com/hc/en-us/articles/34731757350299-RC-5-How-do-I-control-the-RHYTHM-PATTERN-selection-using-an-external-MIDI-controller).
- To come back from the normal modes, double-press EDIT until the red digits appear
  (MIDI, PEDAL, RC-5), or switch the pedal off and on.

### What it sends

| Action | MIDI |
| --- | --- |
| Memory 1-99 | Program Change 1-99 (0-98 on the wire) |
| Play/stop, clear, undo/redo, rhythm, tap | CC 80-84, value 127 and then 0 |
| Loop level, rhythm level | CC 85, 86, value 0-127 |
| Rhythm pattern | CC 87, value 0-74 |

## Install

**[Update page](https://swamp82.github.io/NEXFOOT_RC5/)**: Windows updater, manual and help.

Without the updater, with Python 3.10 or later and Git:

1. Download [firmware.nexfoot](https://swamp82.github.io/NEXFOOT_RC5/firmware/firmware.nexfoot).
2. In this repository: `python -m pip install -r requirements.txt`
3. Connect only the Nexfoot by USB. Hold its power button for two seconds while it starts, to
   enter recovery (UBOOT).
4. Check, without writing anything: `python tools/nexfoot.py update firmware.nexfoot`
5. If the check succeeds, install: `python tools/nexfoot.py update firmware.nexfoot --yes`

The updater makes a full backup first and does not touch the recovery area. If it is
interrupted, the pedal may show nothing: it is probably still in recovery, so repeat step 5.
Read [Recovery and updates](docs/recovery.md) before you start.

## Develop

- `md400_rc5.h`: what the controls do and send. Test: `cc tests/test_rc5.c -o t && ./t`
- `md400_rc5_view.h`: the screen. Preview: `python tools/preview_rc5.py out`
- [LIVTRA's original README](docs/upstream-readme.md) covers building and the rest of the firmware.

Based on [LIVTRA's Nexfoot firmware](https://github.com/LIVTRA-Audio/Nexfoot), with work from
[NEXFOOT 8-Step Controller](https://github.com/Swampguitargear/NEXFOOT_8StepController) and
[NEXFOOT_MMP](https://github.com/Swampguitargear/NEXFOOT_MMP). Apache-2.0; see [NOTICE](NOTICE).
Not affiliated with LIVTRA, BOSS or Roland.
