# ChipPal: CHIP-8 Emulator/Interpreter
ChipPal is a simple, but unique chip8-emulator fully built on C. It features a scaled 64 x 32 pixel screen that ensures a fully visible window for the user. Due to the small size of RAM (4kb/4096 bytes), it makes this interpreter flexible such that any modern computer should be able to run it.

Moreover, it provides a easy-to-navigate main menu for the user, in which the user has access to three tabs, `Games`, `Themes`, and `Credits`.
1. `Games`: Choose a game from a choice of ten, where each game provides the user a set of necessary controls for the game. 
2. `Themes`: Change the theme to the default navy-amber, or a classic black-white, or black-green.
3. `Credits`: Brief info about the emulator.

ChipPal also works to reduce flickering, by applying a fading effect. 

Combining my knowledge of low level concepts that I learnt in my practical programming class + computer architecture class (plus my summertime boredom), I decided making a chip-8 emulator was a great idea in continuing my low level journey. 

## Images
<img width="957" height="479" alt="Screenshot 2026-12-29 172614" src="https://github.com/user-attachments/assets/0584e457-6168-4ecc-8179-ba8f87edf08a" />
<img width="957" height="474" alt="Screenshot 2026-12-29 172622" src="https://github.com/user-attachments/assets/cc2f749a-dcde-4c64-9e2c-9a9a5f7018a7" />
<img width="955" height="478" alt="Screenshot 2026-12-29 172640" src="https://github.com/user-attachments/assets/e71e1ecc-a0d1-4065-831a-dc9160f1e670" />
<img width="957" height="486" alt="Screenshot 2026-12-29 172701" src="https://github.com/user-attachments/assets/09e08477-d0b4-4954-9bab-b928e9b914fc" />
<img width="958" height="477" alt="Screenshot 2026-12-29 172755" src="https://github.com/user-attachments/assets/7521e22a-44e9-4340-b795-6499328e7118" />

## Features
- 64x32 pixel monochrome display scaled up 15x to 960x480
- XOR sprite rendering with collision detection
- Full 16-key hexadecimal keypad support
- Compatible with any standard Chip-8 ROM
- Maps standard keyboard input to the Chip-8 hexadecimal keypad
- Easy to navigate start menu

## Pre-requisities 
- GCC (MINGW)
- SDL2 (specifically at C:\SDL2\)

## How to Run
- Run `make` to compile and to run the Makefile using default settings
- Run `.\chip8.exe` to start the emulator!

## Main Controls
- `Esc` to exit games, back to previous tabs, or back to main menu.
- `Enter` to enter specific tabs, or to quit game. 

## Sources
- [Chip-8 Wikipedia](https://en.wikipedia.org/wiki/CHIP-8#Further_reading)
- [Chip-8 High Level Guide](https://tobiasvl.github.io/blog/write-a-chip-8-emulator/#display)
- [More Chip-8 Games](github.com/kripod/chip8-roms)

  
