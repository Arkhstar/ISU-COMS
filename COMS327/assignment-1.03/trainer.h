#ifndef TRAINER_H
#define TRAINER_H

#include <limits.h>

#include "world.h"
#include "heap.h"

static const int16_t TRAVEL_TIME_TABLE[4][10] = {
    /*                 Border     Plains      Grass     Forest      Water   Mountain       Path       Gate     Center     Market */
    /* PC      */ { INT16_MAX,        10,        20, INT16_MAX, INT16_MAX, INT16_MAX,        10,        10,        10,        10 },
    /* Hiker   */ { INT16_MAX,        10,        15,        15, INT16_MAX,        15,        10, INT16_MAX,        50,        50 },
    /* Rival   */ { INT16_MAX,        10,        20, INT16_MAX, INT16_MAX, INT16_MAX,        10, INT16_MAX,        50,        50 },
    /* Swimmer */ { INT16_MAX, INT16_MAX, INT16_MAX, INT16_MAX,         7, INT16_MAX, INT16_MAX, INT16_MAX, INT16_MAX, INT16_MAX }
};

typedef enum {
    TRAVEL_TYPE_PC,
    TRAVEL_TYPE_HIKER,
    TRAVEL_TYPE_LAND,
    TRAVEL_TYPE_WATER
} travel_type;

typedef enum {
    TRAINER_HIKER,
    TRAINER_RIVAL,
    TRAINER_PACER,
    TRAINER_WANDERER,
    TRAINER_SENTRY,
    TRAINER_EXPLORER
} trainer_type;

typedef struct {
    int8_t x;
    int8_t y;
} player_character;

typedef struct pathfind_node {
    heap_node_t *hn;
    int16_t d;
    int8_t x;
    int8_t y;
} pathfind_node;

int init_player_character(player_character *pc);
int reset_player_character_position(player_character *pc, world *w);

int get_npc_cost_map(player_character pc, world w, travel_type traveller, int16_t *map);
void print_npc_cost_map(int16_t *map, char label[]);

#endif