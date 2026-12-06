# Breakdeck Mini

An eight-voice drum machine for the Miyoo Mini Plus running OnionOS 4.x. The native ARMv7 libretro core uses Onion's bundled RetroArch for audio, display, input and save RAM.

## Install

Extract Breakdeck-MiyooMiniPlus.zip at the root of your OnionOS SD card. The resulting path should be App/Breakdeck/launch.sh. Eject the card, boot the handheld and open Apps → Breakdeck.

## Play

Press Start to hear the starter beat. Pattern 1 starts with kick, snare and hats. Patterns 2–4 start empty. Each has 16 sixteenth notes. The white outline marks the edit cursor and the lime bar follows playback.

| Control | Tracker | Live pads |
|---|---|---|
| D-pad | Move between tracks and steps | Up selects the upper pad row, Down the lower |
| A | Toggle the selected step | Kick or rim |
| B | Audition selected voice | Snare or clap |
| X | Mute or unmute the selected track (orange label) | Closed hat or low tom |
| Y | Open live pads | Open hat or ride |
| Select | Switch view | Switch view |
| Start | Start or stop from step 1 | Same |
| L / R | Decrease / increase tempo by 1 BPM | Same |
| R2 | Cycle through four patterns | Same |
| L2 | Arm or disarm recording | With playback running, record pad hits to the nearest sixteenth |
| Hold Select for 1.25 seconds | Quit and let RetroArch write save RAM | Same |

Pattern edits and tempo use RetroArch save RAM for the bundled Breakdeck.deck file. Keep its filename stable. Exit cleanly before powering down. The device volume buttons control output level.

## Build

Run make -B with an ARM hard-float Linux cross compiler (default arm-linux-gnueabihf-gcc) and Python 3. kit.py synthesizes the bundled PCM kit. The SD archive includes the compiled core.
