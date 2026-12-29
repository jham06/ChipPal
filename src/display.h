#ifndef DISPLAY8_H
#define DISPLAY8_H

#include <SDL2/SDL.h>
#include "chip8.h"
#include <stdbool.h>

extern const int SCREEN_WIDTH; // defined in display.c
extern const int SCREEN_HEIGHT;

int display_init (void); // Initialize sdl2 window + renderer
void display_render (Chip8 *chip); 
int display_handle_input (Chip8 *chip) ; // simply handle display tasks, nothng is returned. 
void display_beep (bool on);
void display_clear (void);
void display_present (void);
void display_text (const char *text, int x, int y, int size);
void display_set_theme (int theme);
void display_clean (void);

#endif