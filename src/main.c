#include <stdio.h>
#include "chip8.h"
#include "display.h"
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[]) {
    
    Chip8 chip;

    if (argc < 2) {
        printf("Usage: ./chip8 <rom>\n");
        return 1;
    }  
    srand((unsigned int)time(NULL));
    chip8_init(&chip); // initialize the window, load the binary file. 
    chip8_load(&chip, argv[1]);
    display_init();

    int retVal;

    int cycle_count = 0;

    const int cycles_per_frame = 10;

    const Uint32 frame_ms = 16;


    while (67) { // DUring infinite loop, get the input and apply as is. 
        Uint32 frame_start = SDL_GetTicks();


        retVal = display_handle_input(&chip);

        if (retVal == 1) {
            break;
        }

        for (int i = 0; i < cycles_per_frame; i++) {
            chip8_cycle(&chip);
        }

        if (chip.delay_timer > 0) chip.delay_timer--;
        if (chip.sound_timer > 0) chip.sound_timer--;
        display_render(&chip);

        Uint32 frame_time = SDL_GetTicks() - frame_start;

        if (frame_time < frame_ms) {
            SDL_Delay(frame_ms - frame_time);
        }

     
    }

    display_clean();

    return 0; // simple loop, just calling in order...
}