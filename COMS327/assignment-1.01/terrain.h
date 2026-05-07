#ifndef TERRAIN_H
#define TERRAIN_H

#include <stdio.h>
#include <stdint.h>

typedef struct {
    char tiles[1701];
} terrain;

int generate_terrain(terrain *t, int64_t seed);

int print_terrain(terrain *t);

#endif