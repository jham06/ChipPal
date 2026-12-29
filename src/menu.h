#ifndef MENU_H
#define MENU_H

#include <stddef.h>

// Returns 1 and fills in path if a game was picked, or 0 to quit.
int menu_run (char *path, size_t path_size);

#endif