#ifndef TERRAIN_H
#define TERRAIN_H

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

typedef struct {
    char tiles[1680];
    int16_t world_x;
    int16_t world_y;
    int64_t seed;
} terrain;

int generate_terrain(terrain *t, uint64_t seed, uint64_t world_seed, int16_t world_pos_x, int16_t world_pos_y);

int print_terrain(terrain *t);

#endif