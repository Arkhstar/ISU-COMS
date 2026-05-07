#include "world.h"

// initialize a new world struct.
//
// Parameters:
//  - world *w: the world struct to initialize.
//
// Returns:
//  - int:  success flag
int init_world(world *w) {
    int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            w->maps[x][y] = NULL;
        }
    }
    w->cur_x = 200;
    w->cur_y = 200;
    w->seed = ((uint64_t)rand() << 32) | (uint64_t)rand();
    return 0;
}

// deconstruct a world struct, freeing any memory it is using.
//
// Parameters:
//  - world *w: the world struct to deconstruct.
//
// Returns:
//  - int:  success flag
int free_world(world *w) {
    int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            if (w->maps[x][y]) {
                free(w->maps[x][y]);
                w->maps[x][y] = NULL;
            }
        }
    }
    return 0;
}

// get the terrain map at the provided (x, y)-coordinates. if
// the terrain map at the provided location has not been initialzied,
// generates a new terrain map at that location.
//
// Parameters:
//  - world *w: the world struct to initialize.
//  - int16_t x:    the x-coordinate of the terrain map.
//  - int16_t y:    the y-coordinate of the terrain map.
//  - terrain *out: is updated to contain the terrain map at the
//      given position.
//
// Returns:
//  - int:  success flag
//      0:  successfully found terrain map.
//      -1: invalid terrain map coordinates.
//      -2: failed to malloc memory for new terrain map.
int get_world_terrain(world *w, int16_t x, int16_t y, terrain *out) {
    if (x < 0 || x >= 401 || y < 0 || y >= 401) {
        return -1;
    }
    if (!(w->maps[x][y])) {
        w->maps[x][y] = malloc(sizeof (terrain));
        if (!w->maps[x][y]) { // malloc failed
            return -2;
        }
        generate_terrain(w->maps[x][y], ((uint64_t)rand() << 32) |
            (uint64_t)rand(), w->seed, x, y);
    }
    *out = *(w->maps[x][y]);
    return 0;
}

// updates the display of the current map.
//
// Paramters:
//  - world *w: the world struct.
//  - int8_t pc_x:  the x-coordinate of the player character.
//  - int8_t pc_y:  the y-coordinate of the player character.
//
// Returns:
//  - int:  success flag.
int update_world_map(world *w, int8_t pc_x, int8_t pc_y) {
    terrain t;
    get_world_terrain(w, w->cur_x, w->cur_y, &t);
    get_terrain_as_chars(&t, w->display);
    w->display[pc_y * 80 + pc_x] = '@';
    return 0;
}

// prints the latest display to the terminal.
//
// Parameters:
//  - world *w: the world struct to read from.
//
// Returns:
//  - int:  success flag.
int print_world_map(world *w) {
    int8_t y, x;
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            printf("%c", *(w->display + y * 80 + x));
        }
        printf("\n");
    }
    return 0;
}