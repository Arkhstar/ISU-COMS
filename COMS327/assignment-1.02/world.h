#ifndef WORLD_H
#define WORLD_H

#include <stdlib.h>

#include "terrain.h"

typedef struct {
    terrain *maps[401][401];
    uint64_t seed;
} world;

int init_world(world *w);
int free_world(world *w);
int get_world_terrain(world *w, int16_t x, int16_t y, terrain *out);

#endif