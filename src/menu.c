#include "menu.h"
#include "display.h"
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>

#define MAX_GAMES 100
#define NAME_SIZE 64

#define TITLE_SIZE 12
#define TEXT_SIZE 5
#define TITLE_SPACE 100 // from the top of the title to the first game
#define ROW_HEIGHT 37
#define MARGIN 30 // smallest gap above and below the menu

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

// how wide display_text will draw this many characters
static int text_width (int length, int size) {
    return (length * 4 - 1) * size;
}

static void draw_menu (int selected) {
    // how many games fit in the window at once
    int visible = (SCREEN_HEIGHT - 2 * MARGIN - TITLE_SPACE) / ROW_HEIGHT;
    int rows = (game_count < visible) ? game_count : visible;

    // center the menu up and down
    int top = (SCREEN_HEIGHT - TITLE_SPACE - rows * ROW_HEIGHT) / 2;

    // center the list left and right, using the longest name
    int longest = 0;
    for (int i = 0; i < game_count; i++) {
        int length = (int)strlen(games[i]) - 4; // don't count ".ch8"
        if (length > longest) longest = length;
    }
    int left = (SCREEN_WIDTH - text_width(longest, TEXT_SIZE)) / 2;

    display_clear();
    display_text("CHIP8", (SCREEN_WIDTH - text_width(5, TITLE_SIZE)) / 2, top, TITLE_SIZE);

    if (game_count == 0) {
        display_text("NO GAMES FOUND", (SCREEN_WIDTH - text_width(14, TEXT_SIZE)) / 2, top + TITLE_SPACE, TEXT_SIZE);
    }

    // once the selection goes past the bottom, scroll the list
    int first = (selected >= visible) ? selected - visible + 1 : 0;

    for (int i = first; i < game_count && i < first + visible; i++) {
        int y = top + TITLE_SPACE + (i - first) * ROW_HEIGHT;

        char name[NAME_SIZE];
        strcpy(name, games[i]);
        name[strlen(name) - 4] = '\0'; // hide the ".ch8"

        if (i == selected) display_text(">", left - 40, y, TEXT_SIZE);
        display_text(name, left, y, TEXT_SIZE);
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