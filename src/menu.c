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

typedef enum {
    SCREEN_MAIN,
    SCREEN_GAMES,
    SCREEN_CONTROLS,
    SCREEN_THEME,
    SCREEN_CREDITS
} Screen;

#define MAIN_COUNT 4
static const char *MAIN_ITEMS[MAIN_COUNT] = {"GAMES", "CHANGE THEME", "CREDITS", "QUIT"};

#define THEME_COUNT 3
static const char *THEME_ITEMS[THEME_COUNT] = {"NAVY AND AMBER", "BLACK AND WHITE", "BLACK AND GREEN"};

#define CREDITS_COUNT 7
static const char *CREDITS[CREDITS_COUNT] = {
    "CREATOR: JUSITN HAM",
    "",
    "GAMES SOURCE: KRIPOD CHIP8 ROMS",
    "EMULATOR GUIDE BY TOBIASVL",
    "",
    "PRESS ESC TO GO BACK"
};

// make sure they are static, so its rememebered while a game is running
static Screen screen = SCREEN_MAIN;
static int main_selected = 0;
static int game_selected = 0;
static int theme_selected = 0;

static const char *game_list[MAX_GAMES]; // points at each name in games[]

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
            game_list[game_count] = games[game_count];
            game_count++;
        }
    }
    closedir(dir);
}

// now, the menu has multiple tabs, and the games tab has a sub-menu
static void draw_list(const char *title, const char *items[], int count, int selected) {
    // how many games fit in the window at once
    int visible = (SCREEN_HEIGHT - 2 * MARGIN - TITLE_SPACE) / ROW_HEIGHT;
    int rows = (count < visible) ? count : visible;

    // center the menu up and down
    int top = (SCREEN_HEIGHT - TITLE_SPACE - rows * ROW_HEIGHT) / 2;

    display_clear();
    display_text(title, LEFT, top, TITLE_SIZE);

    if (game_count == 0) {
        display_text("NO GAMES FOUND", LEFT, top + TITLE_SPACE, TEXT_SIZE);
    }

    // once the selection goes past the bottom, scroll the list
    int first = (selected >= visible) ? selected - visible + 1 : 0;

    for (int i = first; i < game_count && i < first + visible; i++) {
        int y = top + TITLE_SPACE + (i - first) * ROW_HEIGHT;

        char name[NAME_SIZE];
        snprintf(name, sizeof(name), "%s", items[i]);

        char *ending = strstr(name, ".ch8");
        if (ending != NULL) *ending = '\0'; // hide the ".ch8"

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


    // apply the changes to the y so it looks neat. 
    y += ROW_HEIGHT; // blank row
    display_text("ENTER", LEFT, y, TEXT_SIZE);
    display_text("PLAY", ACTION_X, y, TEXT_SIZE);
    y += ROW_HEIGHT;
    display_text("ESC", LEFT, y, TEXT_SIZE);
    display_text("BACK TO GAMES", ACTION_X, y, TEXT_SIZE);

    display_present();
}

static void draw_screen (void) {
    static const char *no_games[] = {"NO GAMES FOUND"};

    switch (screen) {
        case SCREEN_MAIN:
            draw_list("CHIP8", MAIN_ITEMS, MAIN_COUNT, main_selected);
            break;
        case SCREEN_GAMES:
            if (game_count == 0) draw_list("GAMES", no_games, 1, -1);
            else draw_list("GAMES", game_list, game_count, game_selected);
            break;
        case SCREEN_CONTROLS:
            draw_controls(games[game_selected]);
            break;
        case SCREEN_THEME:
            draw_list("THEME", THEME_ITEMS, THEME_COUNT, theme_selected);
            break;
        case SCREEN_CREDITS:
            draw_list("CREDITS", CREDITS, CREDITS_COUNT, -1);
            break;
    }
}

// move the arrow up or down without going past either end
static void move_arrow (int *selected, int count, SDL_Keycode key) {
    if (key == SDLK_UP && *selected > 0) (*selected)--;
    if (key == SDLK_DOWN && *selected < count - 1) (*selected)++;
}

int menu_run (char *path, size_t path_size) {
    // look for roms next to chip8.exe, wherever it was started from
    char folder[512];
    char *base = SDL_GetBasePath();
    snprintf(folder, sizeof(folder), "%sroms", base ? base : "");
    SDL_free(base);

    find_games(folder);
    draw_screen();

    SDL_Event event;
    while (SDL_WaitEvent(&event)) { // sleeps until something happens
        if (event.type == SDL_QUIT) return 0;

        if (event.type == SDL_KEYDOWN) {
            SDL_Keycode key = event.key.keysym.sym;

            // ignore repeats, so holding a key can't skip a screen
            bool enter = key == SDLK_RETURN && event.key.repeat == 0;
            bool esc = key == SDLK_ESCAPE && event.key.repeat == 0;

            switch (screen) {
                case SCREEN_MAIN:
                    move_arrow(&main_selected, MAIN_COUNT, key);
                    if (enter) {
                        // same order as MAIN_ITEMS
                        if (main_selected == 0) screen = SCREEN_GAMES;
                        if (main_selected == 1) screen = SCREEN_THEME;
                        if (main_selected == 2) screen = SCREEN_CREDITS;
                        if (main_selected == 3) return 0; // quit
                    }
                    break;

                case SCREEN_GAMES:
                    move_arrow(&game_selected, game_count, key);
                    if (enter && game_count > 0) screen = SCREEN_CONTROLS;
                    if (esc) screen = SCREEN_MAIN;
                    break;

                case SCREEN_CONTROLS:
                    if (enter) {
                        snprintf(path, path_size, "%s/%s", folder, games[game_selected]);
                        screen = SCREEN_GAMES; // where Esc in the game will bring you
                        return 1;
                    }
                    if (esc) screen = SCREEN_GAMES;
                    break;

                case SCREEN_THEME:
                    move_arrow(&theme_selected, THEME_COUNT, key);
                    display_set_theme(theme_selected); // preview it right away
                    if (enter || esc) screen = SCREEN_MAIN;
                    break;

                case SCREEN_CREDITS:
                    if (enter || esc) screen = SCREEN_MAIN;
                    break;
            }
        }

        draw_screen();
    }
    return 0;
}