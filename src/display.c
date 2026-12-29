#include "chip8.h"
#include "display.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <SDL2/SDL.h>

// add a main menu??

const int scale = 15;
const int SCREEN_WIDTH = 64 * scale;
const int SCREEN_HEIGHT = 32 * scale;

static SDL_Window *window = NULL; // This means file-scoped
static SDL_Renderer *renderer = NULL;

static SDL_Color BACKGROUND = {15, 20, 40, 255}; // dark navy
static SDL_Color FOREGROUND = {255, 176, 0, 255}; //  amber
static SDL_AudioDeviceID audio_device = 0; // 0 means no sound

static const int SAMPLE_RATE = 44100; // cannot keep it const, since the user can change it
static const int TONE_HZ = 440;
static const Sint16 VOLUME = 2000;

// when more sound is needed, SDL calls this
static void audio_callback(void *userdata, Uint8 *stream, int len) {
    static int position = 0;

    (void)userdata;

    Sint16 *samples = (Sint16 *)stream;
    int count = len / (int)sizeof(Sint16);
    int period = SAMPLE_RATE / TONE_HZ; // samples in one full wave

    for (int i = 0; i < count; i++) {
        samples[i] = (position < period / 2) ? VOLUME : - VOLUME;

        position = (position + 1) % period;

    }
}

int display_init (void) {


    if (SDL_Init(SDL_INIT_VIDEO) < 0 ) { 
        printf("SDL could not be initialized. SDL_ERROR: %s\n", SDL_GetError()); // the GetError lets me know if any errors happened inside of any SDL function.
        return 1;
    }
    window = SDL_CreateWindow("CHIP8", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
        
    if (window == NULL) {
        printf("Window could not be created, SDL ERROR: %s\n", SDL_GetError());
        return 1;
    }  
    

    renderer = SDL_CreateRenderer(window, -1, 0);
    
    // this wokrs to keep device silent until you turn it on
    if (renderer == NULL) {
        printf("Renderer could not be created, SDL ERROR: %s\n", SDL_GetError());
        return 1;
    }

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) {
        printf("No sound, SDL ERROR: %s\n", SDL_GetError());
        return 0; // the game still works without sound
    }

    SDL_AudioSpec want = {0};
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = audio_callback;

    audio_device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (audio_device == 0) {
        printf("No sound, SDL ERROR: %s\n", SDL_GetError());
    }
    
    return 0; // This is success.

};


// How brightly each pixel is glowing: 255 is fully on, 0 is off.
static Uint8 glow[64 * 32];
static const int FADE = 40; // how much glow is lost each frame. Higher fades faster.

// Mixes two color values. amount 0 gives all of a, 255 gives all of b.
static Uint8 mix (int a, int b, int amount) {
    return (Uint8)(a + (b - a) * amount / 255);
}

void display_render (Chip8 *chip) {
        SDL_SetRenderDrawColor(renderer, BACKGROUND.r, BACKGROUND.g, BACKGROUND.b, BACKGROUND.a); // set to black first

        SDL_RenderClear(renderer); // This should clear the screen

       
        // biggest whole-number size that fits the window, so pixels stay square
        int pixel = SCREEN_WIDTH / 64;
        if (SCREEN_HEIGHT / 32 < pixel) pixel = SCREEN_HEIGHT / 32;

        // split the leftover space evenly to center the game
        int left = (SCREEN_WIDTH - 64 * pixel) / 2;
        int top = (SCREEN_HEIGHT - 32 * pixel) / 2;

        SDL_Rect rect;
        rect.w = pixel;
        rect.h = pixel; // initialize members of struct. 


        int len = sizeof(chip->display) / sizeof(chip->display[0]);
        SDL_SetRenderDrawColor(renderer, FOREGROUND.r, FOREGROUND.g, FOREGROUND.b, FOREGROUND.a); // now white for drawing. 

        for (int i = 0; i < len; i++) {
            int x = i % 64;
            int y = i / 64; // apply modulo based on dim

            if (chip->display[i] == 1) {
                glow[i] = 255; // on, so full brightness
            } else if (glow[i] > FADE) {
                glow[i] -= FADE; // just turned off, so fade a little
            } else {
                glow[i] = 0;
            }

            if (glow[i] == 0) continue; // nothing to draw

            SDL_SetRenderDrawColor(renderer,
                mix(BACKGROUND.r, FOREGROUND.r, glow[i]),
                mix(BACKGROUND.g, FOREGROUND.g, glow[i]),
                mix(BACKGROUND.b, FOREGROUND.b, glow[i]), 255);

            rect.x = left + x * pixel;
            rect.y = top + y * pixel;
            SDL_RenderFillRect(renderer, &rect);
        }

        // by applying this, if a game erases something and redraws it right away, it only dims slightly instead of blinking. 
        SDL_SetRenderDrawColor(renderer, FOREGROUND.r, FOREGROUND.g, FOREGROUND.b, FOREGROUND.a);

        // thin outline so you can see where the game's edges are
        SDL_Rect border = {left - 2, top - 2, 64 * pixel + 4, 32 * pixel + 4};
        SDL_RenderDrawRect(renderer, &border);

        SDL_RenderPresent(renderer);
}; 

int display_handle_input (Chip8 *chip) {
    SDL_Event event;
    
    // Handle the events. Now i should add how to exit a game

    while(SDL_PollEvent(&event) != 0) {
        // NESTED SWITCH

        switch (event.type) {

            case SDL_QUIT:
                return 1;
                break;
            
            case SDL_KEYDOWN:
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        return 2;
                    case SDLK_1: 
                        chip->keypad[1] = 1;
                        break;
                    case SDLK_2:
                        chip->keypad[2] = 1; 
                        break;
                    case SDLK_3: 
                        chip->keypad[3] = 1;
                        break;
                    case SDLK_4: 
                        chip->keypad[0x0C] = 1;
                        break;
                    case SDLK_q: 
                        chip->keypad[4] = 1;
                        break;
                    case SDLK_w: 
                        chip->keypad[5] = 1;
                        break;
                    case SDLK_e:
                        chip->keypad[6] = 1;
                        break;
                    case SDLK_r: 
                        chip->keypad[0x0D] = 1;
                        break;
                    case SDLK_a:
                        chip->keypad[7] = 1;
                        break;
                    case SDLK_s:
                        chip->keypad[8] = 1;
                        break; 
                    case SDLK_d: 
                        chip->keypad[9] = 1;
                        break;
                    case SDLK_f: 
                        chip->keypad[0x0E] = 1;
                        break;
                    case SDLK_z: 
                        chip->keypad[0x0A] = 1;
                        break;
                    case SDLK_x: 
                        chip->keypad[0] = 1;
                        break;
                    case SDLK_c: 
                        chip->keypad[0x0B] = 1;
                        break;
                    
                    case SDLK_v: 
                        chip->keypad[0x0F] = 1;
                        break;
                }
                break;
            case SDL_KEYUP:
                switch (event.key.keysym.sym) {
                
                    case SDLK_1: 
                        chip->keypad[1] = 0;
                        break;
                    case SDLK_2:
                        chip->keypad[2] = 0; 
                        break;
                    case SDLK_3: 
                        chip->keypad[3] = 0;
                        break;
                    case SDLK_4: 
                        chip->keypad[0x0C] = 0;
                        break;
                    case SDLK_q: 
                        chip->keypad[4] = 0;
                        break;
                    case SDLK_w: 
                        chip->keypad[5] = 0;
                        break;
                    case SDLK_e:
                        chip->keypad[6] = 0;
                        break;
                    case SDLK_r: 
                        chip->keypad[0x0D] = 0;
                        break;
                    case SDLK_a:
                        chip->keypad[7] = 0;
                        break;
                    case SDLK_s:
                        chip->keypad[8] = 0;
                        break; 
                    case SDLK_d: 
                        chip->keypad[9] = 0;
                        break;
                    case SDLK_f: 
                        chip->keypad[0x0E] = 0;
                        break;
                    case SDLK_z: 
                        chip->keypad[0x0A] = 0;
                        break;
                    case SDLK_x: 
                        chip->keypad[0] = 0;
                        break;
                    case SDLK_c: 
                        chip->keypad[0x0B] = 0;
                        break;
                    
                    case SDLK_v: 
                        chip->keypad[0x0F] = 0;
                        break;
                }

                break;
        }
    }

    return 0; // if no quit event. 
};  

void display_beep (bool on) {
    if (audio_device != 0) {
        SDL_PauseAudioDevice(audio_device, on ? 0 : 1); // 0 = play, 1 = pause
    }
}

void display_clean (void) {

    if (audio_device != 0) {
        SDL_CloseAudioDevice(audio_device);
        // close it when you quiet
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();

    // Nice and simple, simply exit and clean the display. 
};

// each character is 3 wide and 5 all, so each digit after the first 0 is one row
static const Uint16 LETTERS[26] = {
    025755, 065656, 034443, 065556, 074647, 074644, 034553, // A-G
    055755, 072227, 011152, 055655, 044447, 057755, 065555, // H-N
    025552, 065644, 025563, 065655, 034216, 072222, 055557, // O-U
    055552, 055775, 055255, 055222, 071247                  // V-Z
};

static const Uint16 DIGITS[10] = {
    075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717
};

void display_clear (void) {
    SDL_SetRenderDrawColor(renderer, BACKGROUND.r, BACKGROUND.g, BACKGROUND.b, BACKGROUND.a);
    SDL_RenderClear(renderer);
}

void display_present (void) {
    SDL_RenderPresent(renderer);
}

// must be in same order as THEME_ITEMS in menu.c
void display_set_theme (int theme) {
    static const SDL_Color backgrounds[] = {
        {15, 20, 40, 255}, // dark navy
        {0, 0, 0, 255},    // black
        {0, 0, 0, 255}     // black
    };
    static const SDL_Color foregrounds[] = {
        {255, 176, 0, 255},   // amber
        {255, 255, 255, 255}, // white
        {0, 255, 65, 255}     // green
    };

    BACKGROUND = backgrounds[theme];
    FOREGROUND = foregrounds[theme];
}

// size is how many real pixels wide each font pixel is
void display_text (const char *text, int x, int y, int size) {
    SDL_SetRenderDrawColor(renderer, FOREGROUND.r, FOREGROUND.g, FOREGROUND.b, FOREGROUND.a);

    for (int i = 0; text[i] != '\0'; i++) {
        char c = text[i];
        Uint16 shape = 0; // anything we don't know is drawn as a space

        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A'; // make it uppercase
        if (c >= 'A' && c <= 'Z') shape = LETTERS[c - 'A'];
        if (c >= '0' && c <= '9') shape = DIGITS[c - '0'];
        if (c == '>') shape = 042124;

        for (int bit = 0; bit < 15; bit++) {
            if (shape & (1 << (14 - bit))) {
                SDL_Rect rect = {x + (bit % 3) * size, y + (bit / 3) * size, size, size};
                SDL_RenderFillRect(renderer, &rect);
            }
        }
        x += 4 * size; // 3 wide plus a gap
    }
}