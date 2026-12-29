#include <stdio.h>
#include "chip8.h"
#include "display.h"
#include "menu.h"
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <time.h>

// Run one game, Return 1 if the window was closed, or 2 if ESC was pressed
static int run_game (const char *path) {
    Chip8 chip;
    chip8_init(&chip);
    chip8_load(&chip, path);

    int retVal;
    const int cycles_per_frame = 10; // run 10 instructions per frame.
    const Uint32 frame_ms = 16;

    while (67) {
        Uint32 frame_start = SDL_GetTicks(); // start a stopwatch

        retVal = display_handle_input(&chip);
        if (retVal != 0) {
            break;
        }

        for (int i = 0; i < cycles_per_frame; i++) {
            chip8_cycle(&chip);
        }

        display_beep(chip.sound_timer > 0);
        if (chip.delay_timer > 0) chip.delay_timer--;
        if (chip.sound_timer > 0) chip.sound_timer--;
        display_render(&chip);

        Uint32 frame_time = SDL_GetTicks() - frame_start;
        if (frame_time < frame_ms) {
            SDL_Delay(frame_ms - frame_time);
        }
    }

    display_beep(false); // don't leave a beep playing in the menu
    return retVal;
}

int main(int argc, char *argv[]) {
    
    srand((unsigned int)time(NULL));

    if (display_init() != 0) {
        return 1;
    }

    int result = 2;

    if (argc >= 2) {
        result = run_game(argv[1]); // run the specific games in the roms foler
    }

    char path[1024];
    while (result == 2 && menu_run(path, sizeof(path))) {
        result = run_game(path);
    }

    display_clean();
    return 0; // simple loop, just calling in order...
}