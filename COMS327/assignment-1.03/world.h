#ifndef WORLD_H
#define WORLD_H

#include <stdio.h>

#include "terrain.h"

typedef struct {
    terrain *maps[401][401];
    char display[1680];
    int16_t cur_x;
    int16_t cur_y;
    uint64_t seed;
} world;

int init_world(world *w);
int free_world(world *w);
int get_world_terrain(world *w, int16_t x, int16_t y, terrain *out);
int update_world_map(world *w, int8_t pc_x, int8_t pc_y);
int print_world_map(world *w);

#endif