#include "menu.h"
#include "display.h"
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>

#define MAX_GAMES 100
#define NAME_SIZE 64
#define VISIBLE 9 // how many games fit on screen at once

static char games[MAX_GAMES][NAME_SIZE];
static int game_count = 0;

// Fill games[] list with every .ch8 file in the folder.
static void find_games (const char *folder) {
    game_count = 0;

    DIR *dir = opendir(folder);
    if (dir == NULL) return;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && game_count < MAX_GAMES) {
        size_t len = strlen(entry->d_name);

        if (len > 4 && len < NAME_SIZE && strcmp(entry->d_name + len - 4, ".ch8") == 0) {
            strcpy(games[game_count], entry->d_name);
            game_count++;
        }
    }
    closedir(dir);
}

static void draw_menu (int selected) {
    display_clear();
    display_text("CHIP8", 60, 30, 12);

    if (game_count == 0) {
        display_text("NO GAMES FOUND", 60, 130, 5);
    }

    // once the selection goes past the bottom, scroll the list
    int first = (selected >= VISIBLE) ? selected - VISIBLE + 1 : 0;

    for (int i = first; i < game_count && i < first + VISIBLE; i++) {
        int y = 130 + (i - first) * 37;

        char name[NAME_SIZE];
        strcpy(name, games[i]);
        name[strlen(name) - 4] = '\0'; // hide the ".ch8"

        if (i == selected) display_text(">", 60, y, 5);
        display_text(name, 100, y, 5);
    }

    display_present();
}

int menu_run (char *path, size_t path_size) {
    // look for roms next to chip8.exe, wherever it was started from
    char folder[512];
    char *base = SDL_GetBasePath();
    snprintf(folder, sizeof(folder), "%sroms", base ? base : "");
    SDL_free(base);

    find_games(folder);

    int selected = 0;
    draw_menu(selected);

    SDL_Event event;
    while (SDL_WaitEvent(&event)) { // sleeps until something happens
        if (event.type == SDL_QUIT) return 0;

        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_UP:
                    if (selected > 0) selected--;
                    break;
                case SDLK_DOWN:
                    if (selected < game_count - 1) selected++;
                    break;
                case SDLK_RETURN:
                    if (game_count > 0) {
                        snprintf(path, path_size, "%s/%s", folder, games[selected]);
                        return 1;
                    }
                    break;
                case SDLK_ESCAPE:
                    return 0;
            }
        }
        draw_menu(selected);
    }
    return 0;
}