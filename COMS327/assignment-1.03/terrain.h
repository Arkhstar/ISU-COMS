#ifndef TERRAIN_H
#define TERRAIN_H

#include <stdlib.h>
#include <stdint.h>

typedef enum {
    TILE_UNSET_NULL = -2,
    TILE_UNSET_ENQUEUED,
    TILE_BORDER,
    TILE_PLAINS,
    TILE_GRASS,
    TILE_FOREST,
    TILE_WATER,
    TILE_MOUNTAIN,
    TILE_PATH,
    TILE_GATE,
    TILE_CENTER,
    TILE_MARKET
} tile_type;

typedef struct {
    tile_type tiles[1680];
    int16_t world_x;
    int16_t world_y;
    int64_t seed;
} terrain;

int generate_terrain(terrain *t, uint64_t seed, uint64_t world_seed, int16_t world_pos_x, int16_t world_pos_y);

void get_terrain_as_chars(terrain *t, char *str);

#endif