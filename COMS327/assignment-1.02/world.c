#include "world.h"

int init_world(world *w) {
    int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            w->maps[x][y] = NULL;
        }
    }
    w->seed = ((uint64_t)rand() << 32) | (uint64_t)rand();
    return 0;
}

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

int get_world_terrain(world *w, int16_t x, int16_t y, terrain *out) {
    if (x < 0 || x >= 401 || y < 0 || y >= 401) {
        return -1;
    }
    if (!(w->maps[x][y])) {
        w->maps[x][y] = malloc(sizeof (terrain));
        if (!w->maps[x][y]) { // malloc failed
            return -1;
        }
        generate_terrain(w->maps[x][y], ((uint64_t)rand() << 32) |
            (uint64_t)rand(), w->seed, x, y);
    }
    *out = *(w->maps[x][y]);
    return 0;
}