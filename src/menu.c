#include "menu.h"
#include "display.h"
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <stdbool.h>

#define MAX_GAMES 100
#define NAME_SIZE 64

#define TITLE_SIZE 12
#define TEXT_SIZE 5
#define TITLE_SPACE 100 // from the top of the title to the first game
#define ROW_HEIGHT 37
#define LEFT 100 // where the title and game names start
#define MARGIN 30 // smallest gap above and below the menu
#define MAX_CONTROLS 5
#define HEADING_SIZE 7
#define HEADING_SPACE 60 // from the top of "CONTROLS" to the first key
#define ACTION_X 240 // where the text beside each key starts

typedef struct {
    const char *key;
    const char *action;
} Control;

typedef struct {
    const char *file;
    Control controls[MAX_CONTROLS]; // unused spots are NULL
} GameControls;

static const GameControls CONTROLS[] = {
    {"AIRPLANE.ch8",    {{"S", "DROP"}}},
    {"BLINKY.ch8",      {{"3", "UP"}, {"E", "DOWN"}, {"A", "LEFT"}, {"S", "RIGHT"}}},
    {"BLITZ.ch8",       {{"W", "DROP BOMB"}}},
    {"COIN.ch8",        {{"NONE", "JUST WATCH"}}},
    {"CONNECT4.ch8",    {{"Q", "LEFT"}, {"E", "RIGHT"}, {"W", "DROP PIECE"}}},
    {"PONG.ch8",        {{"1", "UP"}, {"Q", "DOWN"}}},
    {"SOCCER.ch8",      {{"1", "LEFT PLAYER UP"}, {"Q", "LEFT PLAYER DOWN"}, {"4", "RIGHT PLAYER UP"}, {"R", "RIGHT PLAYER DOWN"}}},
    {"TANK.ch8",        {{"S", "UP"}, {"2", "DOWN"}, {"Q", "LEFT"}, {"E", "RIGHT"}, {"W", "FIRE"}}},
    {"TETRIS.ch8",      {{"W", "LEFT"}, {"E", "RIGHT"}, {"Q", "ROTATE"}, {"A", "DROP"}}},
    {"TICTACTOE.ch8",   {{"1 2 3", "TOP ROW"}, {"Q W E", "MIDDLE ROW"}, {"A S D", "BOTTOM ROW"}}},
    {"UFO.ch8",         {{"Q", "SHOOT LEFT"}, {"W", "SHOOT UP"}, {"E", "SHOOT RIGHT"}}},
    {"ibm_logo.ch8",    {{"NONE", "JUST WATCH"}}},
    {"test_opcode.ch8", {{"NONE", "JUST WATCH"}}},
};

// shown for any game that isn't in the list above
static const GameControls UNKNOWN = {"", {{"1234", "TRY THESE KEYS"}, {"QWER", ""}, {"ASDF", ""}, {"ZXCV", ""}}};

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
    // how many games fit in the window at once
    int visible = (SCREEN_HEIGHT - 2 * MARGIN - TITLE_SPACE) / ROW_HEIGHT;
    int rows = (game_count < visible) ? game_count : visible;

    // center the menu up and down
    int top = (SCREEN_HEIGHT - TITLE_SPACE - rows * ROW_HEIGHT) / 2;

    display_clear();
    display_text("CHIP8", LEFT, top, TITLE_SIZE);

    if (game_count == 0) {
        display_text("NO GAMES FOUND", LEFT, top + TITLE_SPACE, TEXT_SIZE);
    }

    // once the selection goes past the bottom, scroll the list
    int first = (selected >= visible) ? selected - visible + 1 : 0;

    for (int i = first; i < game_count && i < first + visible; i++) {
        int y = top + TITLE_SPACE + (i - first) * ROW_HEIGHT;

        char name[NAME_SIZE];
        strcpy(name, games[i]);
        name[strlen(name) - 4] = '\0'; // hide the ".ch8"

        if (i == selected) display_text(">", LEFT - 40, y, TEXT_SIZE);
        display_text(name, LEFT, y, TEXT_SIZE);
    }

    display_present();
}


// draws the controls screen for each game before entering
static void draw_controls (const char *game) {
    const GameControls *found = &UNKNOWN;
    for (size_t i = 0; i < sizeof(CONTROLS) / sizeof(CONTROLS[0]); i++) {
        if (strcmp(CONTROLS[i].file, game) == 0) found = &CONTROLS[i];
    }

    int count = 0;
    while (count < MAX_CONTROLS && found->controls[count].key != NULL) count++;

    // center up and down, counting a blank row plus the two rows at the bottom
    int top = (SCREEN_HEIGHT - TITLE_SPACE - HEADING_SPACE - (count + 3) * ROW_HEIGHT) / 2;

    char name[NAME_SIZE];
    strcpy(name, game);
    name[strlen(name) - 4] = '\0'; // hide the ".ch8"

    display_clear();
    display_text(name, LEFT, top, TITLE_SIZE);

    int y = top + TITLE_SPACE;
    display_text("CONTROLS", LEFT, y, HEADING_SIZE);
    y += HEADING_SPACE;
    for (int i = 0; i < count; i++) {
        display_text(found->controls[i].key, LEFT, y, TEXT_SIZE);
        display_text(found->controls[i].action, ACTION_X, y, TEXT_SIZE);
        y += ROW_HEIGHT;
    }

    y += ROW_HEIGHT; // blank row
    display_text("ENTER", LEFT, y, TEXT_SIZE);
    display_text("PLAY", ACTION_X, y, TEXT_SIZE);
    y += ROW_HEIGHT;
    display_text("ESC", LEFT, y, TEXT_SIZE);
    display_text("BACK TO MENU", ACTION_X, y, TEXT_SIZE);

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
    bool show_controls = false; // false = game list, true = controls screen
    draw_menu(selected);

    SDL_Event event;
    while (SDL_WaitEvent(&event)) { // sleeps until something happens
        if (event.type == SDL_QUIT) return 0;

        // ignore repeats, so holding Enter can't skip the controls screen
        bool new_press = event.type == SDL_KEYDOWN && event.key.repeat == 0;

        if (show_controls) {
            if (new_press && event.key.keysym.sym == SDLK_RETURN) {
                snprintf(path, path_size, "%s/%s", folder, games[selected]);
                return 1;
            }
            if (new_press && event.key.keysym.sym == SDLK_ESCAPE) {
                show_controls = false;
            }
        } else if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_UP:
                    if (selected > 0) selected--;
                    break;
                case SDLK_DOWN:
                    if (selected < game_count - 1) selected++;
                    break;
                case SDLK_RETURN:
                    if (new_press && game_count > 0) show_controls = true;
                    break;
                case SDLK_ESCAPE:
                    if (new_press) return 0;
                    break;
            }
        }

        if (show_controls) draw_controls(games[selected]);
        else draw_menu(selected);
    }
    return 0;
}