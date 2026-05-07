#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <limits.h>
#include <string.h>
#include <unistd.h>
#include <ncurses.h>

#include "heap.h"

/// Macros ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define infty INT16_MAX
#define VEC2IDX(x, y) (y * 80 + x)
#define GET_RANDOM_SEED (((uint64_t)rand() << 48) ^ ((uint64_t)rand() << 32) ^ ((uint64_t)rand() << 16) ^ ((uint64_t)rand()))

/// Enums /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef enum game_state {
    GAME_STATE_MAP, // 0
    GAME_STATE_TRAINER_LIST,
    GAME_STATE_CENTER,
    GAME_STATE_MARKET,
    GAME_STATE_BATTLE,
    GAME_STATE_MAX
} game_state_t;
typedef enum travel_type {
    TRAVEL_TYPE_PC, // 0
    TRAVEL_TYPE_HIKER,
    TRAVEL_TYPE_LAND,
    TRAVEL_TYPE_WATER
} travel_type_t;
typedef enum trainer_type {
    TRAINER_TYPE_PLAYER, // 0
    TRAINER_TYPE_HIKER,
    TRAINER_TYPE_RIVAL,
    TRAINER_TYPE_PACER,
    TRAINER_TYPE_WANDERER,
    TRAINER_TYPE_SENTRY,
    TRAINER_TYPE_EXPLORER
} trainer_type_t;
typedef enum tile_type {
    TILE_TYPE_UNSET_NULL = -2,
    TILE_TYPE_UNSET_ENQUEUED,
    TILE_TYPE_BORDER, // 0
    TILE_TYPE_PLAINS,
    TILE_TYPE_GRASS,
    TILE_TYPE_FOREST,
    TILE_TYPE_WATER,
    TILE_TYPE_MOUNTAIN,
    TILE_TYPE_PATH,
    TILE_TYPE_GATE,
    TILE_TYPE_CENTER,
    TILE_TYPE_MARKET
} tile_type_t;
typedef enum color_pair_id {
    COLOR_PAIR_ID_BLACK = 1,
    COLOR_PAIR_ID_DARK_GREY,
    COLOR_PAIR_ID_MID_GREY,
    COLOR_PAIR_ID_LIGHT_GREY,
    COLOR_PAIR_ID_WHITE,
    COLOR_PAIR_ID_DARK_RED,
    COLOR_PAIR_ID_LIGHT_RED,
    COLOR_PAIR_ID_DARK_ORANGE,
    COLOR_PAIR_ID_LIGHT_ORANGE,
    COLOR_PAIR_ID_YELLOW,
    COLOR_PAIR_ID_LIGHT_GREEN,
    COLOR_PAIR_ID_DARK_GREEN,
    COLOR_PAIR_ID_BLUE,
    COLOR_PAIR_ID_LIGHT_VIOLET,
    COLOR_PAIR_ID_DARK_VIOLET,
    COLOR_PAIR_ID_PINK
} color_pair_id_t;

/// Look-Up Tables ////////////////////////////////////////////////////////////////////////////////////////////////////////
const int16_t TABLE_TRAVEL_COST[4][10] = {
    { infty,    10,    20, infty, infty, infty,    10, infty,    10,    10 },
    { infty,    10,    15,    15, infty,    15,    10, infty,    50,    50 },
    { infty,    10,    20, infty, infty, infty,    10, infty,    50,    50 },
    { infty, infty, infty, infty,     7, infty, infty, infty, infty, infty }
};
const char TABLE_TRAINER_CHARACTER[7] = { '@', 'h', 'r', 'p', 'w', 's', 'e' };
const char *TABLE_TRAINER_TITLES[6] = { "   Hiker", "   Rival", "   Pacer", "Wanderer", "  Sentry", "Explorer" };
const char TABLE_TILE_CHARACTER[10] = { '%', '.', ':', '^', '~', '%', '#', '#', 'C', 'M' };
const color_pair_id_t TABLE_TILE_COLORS[10] = { COLOR_PAIR_ID_DARK_ORANGE, COLOR_PAIR_ID_LIGHT_GREEN, COLOR_PAIR_ID_DARK_GREEN, COLOR_PAIR_ID_DARK_GREEN, COLOR_PAIR_ID_BLUE, COLOR_PAIR_ID_LIGHT_ORANGE, COLOR_PAIR_ID_YELLOW, COLOR_PAIR_ID_YELLOW, COLOR_PAIR_ID_DARK_RED, COLOR_PAIR_ID_DARK_VIOLET };
const char *TABLE_OVERWORLD_MESSAGES[81] = {
    "                                                                                ", // clear message bar
    "This Hiker has already been defeated! Nice job!                                 ",
    "This Rival has already been defeated! Nice job!                                 ",
    "This Pacer has already been defeated! Nice job!                                 ",
    "This Wanderer has already been defeated! Nice job!                              ",
    "This Sentry has already been defeated! Nice job!                                ",
    "This Explorer has already been defeated! Nice job!                              ",
    "That input is not valid at this time.                                           ",
    "The way forward is blocked... Maybe there's another way?                        "
};

/// Queue /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct queue_item {
    struct queue_item *next;
    int8_t x, y;
} queue_item_t;
typedef struct queue {
    queue_item_t *front, *back;
} queue_t;
void init_queue(queue_t *self) {
    self->back = self->front = NULL;
}
void free_queue(queue_t *self) {
    queue_item_t *tmp;
    while (self->front) {
        tmp = self->front;
        self->front = self->front->next;
        free(tmp);
    }
}
int push_queue(queue_t *self, const int8_t x, const int8_t y) {
    queue_item_t *tmp;
    if (!(tmp = malloc(sizeof (*tmp)))) {
        return -1;
    }
    tmp->x = x;
    tmp->y = y;
    tmp->next = NULL;
    if (!self->back) {
        self->front = tmp;
    }
    else {
        self->back->next = tmp;
    }
    self->back = tmp;
    return 0;
}
int pop_queue(queue_t *self, int8_t *x, int8_t *y) {
    queue_item_t *tmp;
    if (!self->front) {
        return -1;
    }
    *x = self->front->x;
    *y = self->front->y;
    tmp = self->front;
    self->front = self->front->next;
    if (!self->front) {
        self->back = NULL;
    }
    free(tmp);
    return 0;
}

/// Terrain ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct terrain_map {
    tile_type_t tiles[1680];
    int16_t world_x, world_y;
    int16_t gate_n, gate_e, gate_s, gate_w, town_center;
    uint64_t seed;
} terrain_map_t;
void count_neighbors_terrain_map(tile_type_t t, int8_t *g, int8_t *p, int8_t *f, int8_t *w, int8_t *m, int8_t *e) {
    switch(t) {
    case TILE_TYPE_GRASS:
        (*g)++;
        break;
    case TILE_TYPE_PLAINS:
        (*p)++;
        break;
    case TILE_TYPE_FOREST:
        (*f)++;
        break;
    case TILE_TYPE_WATER:
        (*w)++;
        break;
    case TILE_TYPE_MOUNTAIN:
        (*m)++;
        break;
    default:
        (*e)++;
    }
}
tile_type_t collapse_tile_terrain_map(tile_type_t ul, tile_type_t uu, tile_type_t ur, tile_type_t dl, tile_type_t dd, tile_type_t dr, tile_type_t ll, tile_type_t rr) {
    int8_t grass, plains, forests, water, mountains, empty;
    grass = plains = forests = water = mountains = empty = 0;
    count_neighbors_terrain_map(uu, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors_terrain_map(dd, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors_terrain_map(ll, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors_terrain_map(rr, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors_terrain_map(ul, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors_terrain_map(ur, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors_terrain_map(dl, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors_terrain_map(dr, &grass, &plains, &forests, &water, &mountains, &empty);

    if (empty >= 7) {
        if (grass) { return TILE_TYPE_GRASS; }
        if (plains) { return TILE_TYPE_PLAINS; }
        if (forests) { return TILE_TYPE_FOREST; }
        if (water) { return TILE_TYPE_WATER; }
        if (mountains) { return TILE_TYPE_MOUNTAIN; }
    }
    else if (empty == 6) {
        if (grass) { return TILE_TYPE_GRASS; }
        if (plains) { return TILE_TYPE_PLAINS; }
        if (water) { return TILE_TYPE_WATER; }
    }

    if (water >= 3) {
        if (mountains > 0 || plains > 0) { return TILE_TYPE_PLAINS; }
        return TILE_TYPE_WATER;
    }
    else if (water > 0) {
        if (mountains > 0) { return TILE_TYPE_PLAINS; }
        return TILE_TYPE_GRASS;
    }

    if (mountains >= 3) { return TILE_TYPE_MOUNTAIN; }
    else if (mountains > 0) {
        if (plains > 0) { return TILE_TYPE_PLAINS; }
        if (grass > 0 || forests > 0) { return TILE_TYPE_GRASS; }
    }

    if (forests >= 3) { return TILE_TYPE_FOREST; }
    else if (forests == 2) { return TILE_TYPE_GRASS; }
    else if (forests == 1) {
        if (grass > 0) { return TILE_TYPE_FOREST; }
        if (plains > 0) { return TILE_TYPE_GRASS; }
    }

    if (grass > 0 && plains > 0) { return TILE_TYPE_GRASS; }
    if (grass >= 3) { return TILE_TYPE_GRASS; }
    if (plains >= 3) { return TILE_TYPE_PLAINS; }

    return TILE_TYPE_PLAINS;
}
void generate_path_random_walk_terrain_map(terrain_map_t *self, int8_t x, int8_t y, int8_t gx, int8_t gy, uint64_t seed) {
    uint64_t f;
    while(x != gx || y != gy) {
        self->tiles[VEC2IDX(x, y)] = TILE_TYPE_PATH;
        if (x != gx && y != gy) {
            if (seed & 1) {
                x += gx - x > 0 ? 1 : -1;
            }
            else {
                y += gy - y > 0 ? 1 : -1;
            }
        }
        else if (x != gx) {
            x += gx - x > 0 ? 1 : -1;
        }
        else {
            y += gy - y > 0 ? 1 : -1;
        }
        f = 0;
        f ^= (seed >> 8) & 1;
        f ^= (seed >> 6) & 1;
        f ^= (seed >> 5) & 1;
        f ^= (seed >> 4) & 1;
        seed = (seed >> 1) | (f << 3);
    }
    self->tiles[VEC2IDX(gx, gy)] = TILE_TYPE_PATH;
}
void generate_town_terrain_map(terrain_map_t *self, int8_t ox, int8_t oy, uint64_t seed, bool c, bool m) {
    int8_t x, y;
    int16_t count, i, j;
    count = 0;
    i = j = -1;
    for (x = ox - 3; x < ox + 4; x++) {
        for (y = oy - 3; y < oy + 4; y++) {
            if (x < 1 || x > 78 || y < 1 || y > 19 || self->tiles[VEC2IDX(x, y)]== TILE_TYPE_PATH) {
                continue;
            }
            if ((x - ox) * (x - ox) + (y - oy) * (y - oy) <= 9) {
                self->tiles[VEC2IDX(x, y)] = TILE_TYPE_PLAINS;
                if (!(seed % ++count)) {
                    i = VEC2IDX(x, y);
                }
                else if (count > 1 && !(seed % (count - 1))) {
                    j = VEC2IDX(x, y);
                }
            }
        }
    }
    if (c && i >= 0) {
        self->tiles[i] = TILE_TYPE_CENTER;
    }
    if (m && j >= 0) {
        self->tiles[j] = TILE_TYPE_MARKET;
    }
}
int init_terrain_map(terrain_map_t *self, uint64_t seed, uint64_t world_seed, int16_t world_x, int16_t world_y) {
    int8_t x, y, n, e, s, w;
    int16_t tmp;

    queue_t q;
    init_queue(&q);

    self->world_x = world_x;
    self->world_y = world_y;
    self->seed = seed;

    for (x = 0; x < 80; x++) {
        self->tiles[x] = TILE_TYPE_BORDER;
        self->tiles[1600 + x] = TILE_TYPE_BORDER;
    }
    for (y = 0; y < 21; y++) {
        tmp = y * 80;
        self->tiles[tmp] = TILE_TYPE_BORDER;
        self->tiles[tmp + 79] = TILE_TYPE_BORDER;
    }
    for (y = 1; y < 20; y++) {
        for (x = 1; x < 79; x++) {
            self->tiles[VEC2IDX(x, y)] = TILE_TYPE_UNSET_NULL;
        }
    }

    if (seed & 1) {
        y = (seed & 2) ? 1 : 19;
        x = ((seed >> 19) & 0x7F) % 78 + 1;
    }
    else {
        x = (seed & 2) ? 1 : 78;
        y = ((seed >> 19) & 0x7F) % 19 + 1;
    }
    self->tiles[VEC2IDX(x, y)] = TILE_TYPE_MOUNTAIN;
    if (push_queue(&q, x, y)) {
        goto init_terrain_map_qpush_fail;
    }
    x = ((seed >> 17) & 0x3F) % 39 + 39;
    y = ((seed >> 29) & 0x7F) % 15 + 5;
    self->tiles[VEC2IDX(x, y)] = TILE_TYPE_FOREST;
    if (push_queue(&q, x, y)) {
        goto init_terrain_map_qpush_fail;
    }
    x = (seed & 0x7F) % 78 + 1;
    y = ((seed >> 7) & 0x7F) % 19 + 1;
    self->tiles[VEC2IDX(x, y)] = TILE_TYPE_PLAINS;
    if (push_queue(&q, x, y)) {
        goto init_terrain_map_qpush_fail;
    }
    x = ((seed >> 14) & 0x7F) % 78 + 1;
    y = ((seed >> 21) & 0x7F) % 19 + 1;
    self->tiles[VEC2IDX(x, y)] = TILE_TYPE_GRASS;
    if (push_queue(&q, x, y)) {
        goto init_terrain_map_qpush_fail;
    }
    x = ((seed >> 28) & 0x7F) % 78 + 1;
    y = ((seed >> 35) & 0x7F) % 19 + 1;
    self->tiles[VEC2IDX(x, y)] = TILE_TYPE_WATER;
    if (push_queue(&q, x, y)) {
        goto init_terrain_map_qpush_fail;
    }
    x = ((seed >> 42) & 0x7F) % 78 + 1;
    y = ((seed >> 49) & 0x7F) % 19 + 1;
    self->tiles[VEC2IDX(x, y)] = TILE_TYPE_GRASS;
    if (push_queue(&q, x, y)) {
        goto init_terrain_map_qpush_fail;
    }
    x = ((seed >> 56) & 0x7F) % 78 + 1;
    y = ((seed >> 31) & 0x7F) % 19 + 1;
    self->tiles[VEC2IDX(x, y)] = TILE_TYPE_PLAINS;
    if (push_queue(&q, x, y)) {
        goto init_terrain_map_qpush_fail;
    }
    while (!pop_queue(&q, &x, &y)) {
        tmp = VEC2IDX(x, y);
        if (self->tiles[tmp] == TILE_TYPE_UNSET_ENQUEUED) {
            self->tiles[tmp] = collapse_tile_terrain_map(self->tiles[tmp - 81],
                self->tiles[tmp - 80], self->tiles[tmp - 79], self->tiles[tmp + 79],
                self->tiles[tmp + 80], self->tiles[tmp + 81], self->tiles[tmp - 1],
                self->tiles[tmp + 1]);
        }
        if (x < 79 && self->tiles[tmp + 1] == TILE_TYPE_UNSET_NULL) {
            self->tiles[tmp + 1] = TILE_TYPE_UNSET_ENQUEUED;
            if (push_queue(&q, x + 1, y)) {
                goto init_terrain_map_qpush_fail;
            }
        }
        if (x > 1 && self->tiles[tmp - 1] == TILE_TYPE_UNSET_NULL) {
            self->tiles[tmp - 1] = TILE_TYPE_UNSET_ENQUEUED;
            if (push_queue(&q, x - 1, y)) {
                goto init_terrain_map_qpush_fail;
            }
        }
        if (y < 19 && self->tiles[tmp + 80] == TILE_TYPE_UNSET_NULL) {
            self->tiles[tmp + 80] = TILE_TYPE_UNSET_ENQUEUED;
            if (push_queue(&q, x, y + 1)) {
                goto init_terrain_map_qpush_fail;
            }
        }
        if (y > 1 && self->tiles[tmp - 80] == TILE_TYPE_UNSET_NULL) {
            self->tiles[tmp - 80] = TILE_TYPE_UNSET_ENQUEUED;
            if (push_queue(&q, x, y - 1)) {
                goto init_terrain_map_qpush_fail;
            }
        }
    }
    free_queue(&q);

    n = ((world_seed ^ ((uint64_t)(world_x) << 16 | (uint64_t)(world_y - 1)))) % 78 + 1;
    s = ((world_seed ^ ((uint64_t)(world_x) << 16 | (uint64_t)(world_y)))) % 78 + 1;
    e = ((world_seed ^ ((uint64_t)(world_x + 1) << 16 | (uint64_t)(world_y)))) % 19 + 1;
    w = ((world_seed ^ ((uint64_t)(world_x) << 16 | (uint64_t)(world_y)))) % 19 + 1;
    y = (((seed << 2) ^ seed) & 0x7F) % 9 + 6;
    x = (((seed << 3) ^ seed) & 0x7F) % 66 + 7;
    if (world_x > 0) {
        generate_path_random_walk_terrain_map(self, 1, w, x, y, seed);
        self->gate_w = w * 80;
        self->tiles[self->gate_w] = TILE_TYPE_GATE;
    }
    else {
        self->gate_w = -1;
    }
    if (world_x < 400) {
        generate_path_random_walk_terrain_map(self, 78, e, x, y, seed);
        self->gate_e = e * 80 + 79;
        self->tiles[self->gate_e] = TILE_TYPE_GATE;
    }
    else {
        self->gate_e = -1;
    }
    if (world_y > 0) {
        generate_path_random_walk_terrain_map(self, n, 1, x, y, seed);
        self->gate_n = n;
        self->tiles[self->gate_n] = TILE_TYPE_GATE;
    }
    else {
        self->gate_n = -1;
    }
    if (world_y < 400) {
        generate_path_random_walk_terrain_map(self, s, 19, x, y, seed);
        self->gate_s = 1600 + s;
        self->tiles[self->gate_s] = TILE_TYPE_GATE;
    }
    else {
        self->gate_s = -1;
    }

    self->town_center = VEC2IDX(x, y);
    if (world_x == world_y && world_x == 200) {
        generate_town_terrain_map(self, x, y, seed >> 19, true, true);
    }
    else if (((seed >> 13) ^ seed) % 100 > (tmp = 50 - 45 * (abs(world_x - 200) + abs(world_y - 200)) / 200)) {
        if (((seed >> 27) ^ seed) % 100 > tmp) {
            generate_town_terrain_map(self, x, y, seed >> 19, true, true);
        }
        else {
            generate_town_terrain_map(self, x, y, seed >> 19, (seed & 128) == 0, (seed & 128) != 0);
        }
    }

    return 0;

    init_terrain_map_qpush_fail:
    free_queue(&q);
    return -1;
}
void get_drawable_terrain_map(terrain_map_t *self, char strs[21][80], color_pair_id_t clrs[21][80]) {
    int8_t x, y;
    int16_t tmp;
    for (y = 0; y < 21; y++) {
        tmp = VEC2IDX(0, y);
        for (x = 0; x < 80; x++) {
            if (self->tiles[tmp] < 0) {
                strs[y][x] = '+';
                clrs[y][x] = COLOR_PAIR_ID_WHITE;
            }
            else {
                strs[y][x] = TABLE_TILE_CHARACTER[self->tiles[tmp]];
                clrs[y][x] = TABLE_TILE_COLORS[self->tiles[tmp]];
            }
            tmp += 1;
        }
    }
}

/// Trainers //////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct trainer {
    int8_t x, y, d;
    int16_t idx;
    trainer_type_t type;
    travel_type_t travel;
    bool defeated;
} trainer_t;
typedef struct node_npc_pathfind {
    heap_node_t *hn;
    int16_t d;
    int8_t x, y;
} node_npc_pathfind_t;
int32_t cmp_npc_pathfind(const void *k, const void *w) {
    return (int32_t)((node_npc_pathfind_t *)k)->d - (int32_t)((node_npc_pathfind_t *)w)->d;
}
typedef struct node_turn_order {
    heap_node_t *hn;
    int32_t time;
    trainer_t *trainer;
} node_turn_order_t;
int32_t cmp_turn_order(const void *k, const void *w) {
    node_turn_order_t *ck = (node_turn_order_t *)k;
    node_turn_order_t *cw = (node_turn_order_t *)w;
    if (ck->time == cw->time) {
        return (int32_t)(ck->trainer->idx - cw->trainer->idx);
    }
    return ck->time - cw->time;
}
typedef struct trainer_map {
    trainer_t *map[1680];
    int16_t num_trainers;
    heap_t turn_order;
    node_turn_order_t *turn_order_nodes;
    uint64_t seed;
} trainer_map_t;
void init_trainer(trainer_t *self, int8_t bx, int8_t by, int16_t serial, trainer_type_t type, travel_type_t travel, trainer_map_t *trainers) {
    self->x = bx;
    self->y = by;
    self->idx = serial;
    self->type = type;
    self->travel = travel;
    self->defeated = false;
    self->d = -1;
    trainers->map[VEC2IDX(bx, by)] = self;
}
int get_random_position_trainer_map(trainer_map_t *self, terrain_map_t *terrain, uint64_t s, bool can_be_water, int8_t *x, int8_t *y, tile_type_t *tile) {
    int16_t i, tmp;
    int8_t tx, ty;
    tx = ((s << 13) ^ s) % 78 + 1;
    ty = ((s >> 7) ^ s) % 19 + 1;
    for (i = 0; i < 1482; i++) {
        tmp = VEC2IDX(tx, ty);
        if (!self->map[tmp]) {
            if ((terrain->tiles[tmp] != TILE_TYPE_WATER || can_be_water)) {
                *x = tx;
                *y = ty;
                if (tile) {
                    *tile = terrain->tiles[tmp];
                }
                return 0;
            }
        }
        tx++;
        if (tx >= 79) {
            tx = 1;
            ty++;
        }
        if (ty >= 20) {
            ty = 1;
        }
    }
    return -1;
}
int init_trainer_map(trainer_map_t *self, terrain_map_t *terrain, int16_t ntrainers, uint64_t seed, int8_t pc_x, int8_t pc_y) {
    int8_t x, y;
    int16_t tmp;

    self->num_trainers = ntrainers;
    self->seed = seed;

    if (!(self->turn_order_nodes = calloc(ntrainers + 1, sizeof (node_turn_order_t)))) {
        return -2;
    }

    heap_init(&(self->turn_order), cmp_turn_order, NULL);

    for (tmp = 0; tmp < 1680; tmp++) {
        self->map[tmp] = NULL;
    }

    if (!(self->turn_order_nodes[0].trainer = malloc(sizeof (trainer_t)))) {
        return -1;
    }
    init_trainer(
        self->turn_order_nodes[0].trainer,
        pc_x > 0 && pc_x < 79 ? pc_x : terrain->town_center % 80,
        pc_y > 0 && pc_y < 19 ? pc_y : terrain->town_center / 80,
        0,
        TRAINER_TYPE_PLAYER,
        TRAVEL_TYPE_PC,
        self
    );
    self->turn_order_nodes[0].hn = heap_insert(&(self->turn_order), &(self->turn_order_nodes[0]));
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 16;
    if (ntrainers > 0) {
        if (!(self->turn_order_nodes[1].trainer = malloc(sizeof (trainer_t)))) {
            return -1;
        }
        if (ntrainers > 1) {
            if (!(self->turn_order_nodes[2].trainer = malloc(sizeof (trainer_t)))) {
                return -1;
            }
            get_random_position_trainer_map(self, terrain, seed, false, &x, &y, NULL);
            init_trainer(
                self->turn_order_nodes[1].trainer,
                x,
                y,
                1,
                TRAINER_TYPE_HIKER,
                TRAVEL_TYPE_HIKER,
                self
            );
            self->turn_order_nodes[1].hn = heap_insert(&(self->turn_order), &(self->turn_order_nodes[1]));
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 16;
            get_random_position_trainer_map(self, terrain, seed, false, &x, &y, NULL);
            init_trainer(
                self->turn_order_nodes[2].trainer,
                x,
                y,
                2,
                TRAINER_TYPE_RIVAL,
                TRAVEL_TYPE_LAND,
                self
            );
            self->turn_order_nodes[2].hn = heap_insert(&(self->turn_order), &(self->turn_order_nodes[2]));
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 16;
            tile_type_t requested_tile_type;
            for (tmp = 3; tmp <= ntrainers; tmp++) {
                if (!(self->turn_order_nodes[tmp].trainer = malloc(sizeof (trainer_t)))) {
                    return -1;
                }
                get_random_position_trainer_map(self, terrain, seed, true, &x, &y, &requested_tile_type);
                trainer_type_t requested_trainer_type;
                requested_trainer_type = ((requested_tile_type == TILE_TYPE_FOREST || requested_tile_type == TILE_TYPE_MOUNTAIN) ? TRAINER_TYPE_HIKER :
                    (requested_tile_type == TILE_TYPE_WATER ? (seed & 1 ? TRAINER_TYPE_PACER : TRAINER_TYPE_WANDERER) :
                        ((seed >> 13) % 5 + 2))
                );
                init_trainer(
                    self->turn_order_nodes[tmp].trainer,
                    x,
                    y,
                    tmp,
                    requested_trainer_type,
                    requested_trainer_type == TRAINER_TYPE_HIKER ? TRAVEL_TYPE_HIKER : (requested_tile_type == TILE_TYPE_WATER ? TRAVEL_TYPE_WATER : TRAVEL_TYPE_LAND),
                    self
                );
                self->turn_order_nodes[tmp].hn = heap_insert(&(self->turn_order), &(self->turn_order_nodes[tmp]));
                seed ^= seed << 13;
                seed ^= seed >> 7;
                seed ^= seed << 16;
            }
        }
        else {
            get_random_position_trainer_map(self, terrain, seed, false, &x, &y, NULL);
            init_trainer(
                self->turn_order_nodes[1].trainer,
                x,
                y,
                1,
                seed & 23 ? TRAINER_TYPE_HIKER : TRAINER_TYPE_RIVAL,
                seed & 23 ? TRAVEL_TYPE_HIKER : TRAVEL_TYPE_LAND,
                self
            );
            self->turn_order_nodes[1].hn = heap_insert(&(self->turn_order), &(self->turn_order_nodes[1]));
        }
    }

    return 0;
}
void free_trainer_map(trainer_map_t *self) {
    int16_t i;
    heap_delete(&(self->turn_order));
    if (self->turn_order_nodes) {
        for (i = 0; i <= self->num_trainers; i++) {
            if (self->turn_order_nodes[i].trainer) {
                free(self->turn_order_nodes[i].trainer);
            }
        }
        free(self->turn_order_nodes);
        self->turn_order_nodes = NULL;
    }
}
void calculate_cost_map_trainer_map(trainer_map_t *self, terrain_map_t *terrain, int8_t pc_x, int8_t pc_y, travel_type_t traveller, int16_t *out) {
    int8_t x, nx, y, ny;
    int16_t c;
    heap_t h;

    node_npc_pathfind_t nodes[21][80];
    node_npc_pathfind_t *curr;

    static const int8_t DX[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
    static const int8_t DY[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };

    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            nodes[y][x].d = infty;
            nodes[y][x].x = x;
            nodes[y][x].y = y;
            nodes[y][x].hn = NULL;
        }
    }
    heap_init(&h, cmp_npc_pathfind, NULL);

    nodes[pc_y][pc_x].d = 0;
    nodes[pc_y][pc_x].hn = heap_insert(&h, &nodes[pc_y][pc_x]);

    while ((curr = heap_remove_min(&h))) {
        curr->hn = NULL;
        if (curr->d == infty) {
            continue;
        }
        for (x = 0; x < 8; x++) {
            nx = curr->x + DX[x];
            ny = curr->y + DY[x];
            if (nx < 0 || nx >= 80 || ny < 0 || ny >= 21) {
                continue;
            }
            c = TABLE_TRAVEL_COST[traveller][terrain->tiles[VEC2IDX(nx, ny)]];
            if (c <= 0 || c >= infty) {
                continue;
            }
            else {
                c += curr->d;
            }
            if (c < nodes[ny][nx].d) {
                nodes[ny][nx].d = c;
                if (!nodes[ny][nx].hn) {
                    nodes[ny][nx].hn = heap_insert(&h, &nodes[ny][nx]);
                }
                else {
                    heap_decrease_key_no_replace(&h, nodes[ny][nx].hn);
                }
            }
        }
    }
    heap_delete(&h);
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            *(out + VEC2IDX(x, y)) = nodes[y][x].d;
        }
    }
}
void get_drawable_trainer_map(trainer_map_t *self, char strs[21][80], color_pair_id_t clrs[21][80]) {
    int8_t x, y;
    int16_t tmp;
    // TODO: update to get the locations of each trainer, rather than looping through the grid
    for (y = 0; y < 21; y++) {
        tmp = VEC2IDX(0, y);
        for (x = 0; x < 80; x++) {
            if (self->map[tmp]) {
                strs[y][x] = TABLE_TRAINER_CHARACTER[self->map[tmp]->type];
                clrs[y][x] = self->map[tmp]->defeated ? COLOR_PAIR_ID_MID_GREY : COLOR_PAIR_ID_WHITE;
            }
            tmp += 1;
        }
    }
}

/// World /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct world_map {
    terrain_map_t *boards[401][401];
    trainer_map_t *trainers[401][401];
    int16_t x, y, num_trainers_origin;
    uint64_t seed;
    trainer_t *pc;
    int16_t cost_map[4][1680];
} world_map_t;
void init_world_map(world_map_t *self) {
    int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            self->boards[x][y] = NULL;
        }
    }
    self->x = 200;
    self->y = 200;
    self->num_trainers_origin = 10;
    self->seed = GET_RANDOM_SEED;
}
void free_world_map(world_map_t *self) {
    int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            if (self->boards[x][y]) {
                free(self->boards[x][y]);
                self->boards[x][y] = NULL;
            }
            if (self->trainers[x][y]) {
                free_trainer_map(self->trainers[x][y]);
                free(self->trainers[x][y]);
                self->trainers[x][y] = NULL;
            }
        }
    }
}
int get_board_world_map(world_map_t *self, int16_t x, int16_t y, terrain_map_t **out_terrain, trainer_map_t **out_trainers) {
    if (x < 0 || x >= 401 || y < 0 || y >= 401) {
        return -1;
    }
    int8_t pc_x, pc_y;
    if (!self->boards[x][y]) {
        self->boards[x][y] = malloc(sizeof (terrain_map_t));
        if (!self->boards[x][y]) {
            return -2;
        }
        if (init_terrain_map(self->boards[x][y], GET_RANDOM_SEED, self->seed, x, y)) {
            return -3;
        }
    }
    if (!self->trainers[x][y]) {
        self->trainers[x][y] = malloc(sizeof (trainer_map_t));
        if (!self->trainers[x][y]) {
            return -4;
        }
        pc_x = pc_y = -1;
        if (init_trainer_map(self->trainers[x][y], self->boards[x][y], self->num_trainers_origin, GET_RANDOM_SEED, pc_x, pc_y)) {
            return -5;
        }
    }
    if (out_terrain) {
        *out_terrain = self->boards[x][y];
    }
    if (out_trainers) {
        *out_trainers = self->trainers[x][y];
    }
    self->pc = self->trainers[x][y]->turn_order_nodes[0].trainer;
    return 0;
}
void recompute_cost_maps_world_map(world_map_t *self) {
    trainer_map_t *trainers;
    terrain_map_t *terrain;
    if (!get_board_world_map(self, self->x, self->y, &terrain, &trainers)) {
        calculate_cost_map_trainer_map(trainers, terrain, self->pc->x, self->pc->y, TRAVEL_TYPE_PC, self->cost_map[0]);
        calculate_cost_map_trainer_map(trainers, terrain, self->pc->x, self->pc->y, TRAVEL_TYPE_HIKER, self->cost_map[1]);
        calculate_cost_map_trainer_map(trainers, terrain, self->pc->x, self->pc->y, TRAVEL_TYPE_LAND, self->cost_map[2]);
        calculate_cost_map_trainer_map(trainers, terrain, self->pc->x, self->pc->y, TRAVEL_TYPE_WATER, self->cost_map[3]);
    }
}

/// Globals ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
static game_state_t current_game_state;
static bool flag_has_quit;

// map
static world_map_t world;
static terrain_map_t *current_terrain_map;
static trainer_map_t *current_trainer_map;
static heap_t *overworld_turn_queue;
static uint8_t overworld_message_id;

// trainer list
static int16_t trainer_list_scroll;

// battle
static trainer_t *opponent;

/// Rendering /////////////////////////////////////////////////////////////////////////////////////////////////////////////
int16_t new_custom_color(const uint8_t r, const uint8_t g, const uint8_t b) {
    static int16_t color_id = COLOR_WHITE;
    init_color(++color_id, (int)(r * 3.90625), (int)(g * 3.90625), (int)(b * 3.90625));
    return color_id;
}
void init_color_pairs() {
    int16_t black = new_custom_color(0x00, 0x00, 0x00);
    int16_t dark_grey = new_custom_color(0x62, 0x62, 0x62);
    int16_t mid_grey = new_custom_color(0x89, 0x89, 0x89);
    int16_t light_grey = new_custom_color(0xAD, 0xAD, 0xAD);
    int16_t white = new_custom_color(0xFF, 0xFF, 0xFF);
    int16_t dark_red = new_custom_color(0x9F, 0x4E, 0x44);
    int16_t light_red = new_custom_color(0xCB, 0x7E, 0x75);
    int16_t dark_orange = new_custom_color(0x6D, 0x54, 0x12);
    int16_t light_orange = new_custom_color(0xA1, 0x68, 0x3C);
    int16_t yellow = new_custom_color(0xC9, 0xD4, 0x87);
    int16_t light_green = new_custom_color(0x9A, 0xE2, 0x9B);
    int16_t dark_green = new_custom_color(0x5C, 0xAB, 0x5E);
    int16_t blue = new_custom_color(0x6A, 0xBF, 0xC6);
    int16_t light_violet = new_custom_color(0x88, 0x7E, 0xCB);
    int16_t dark_violet = new_custom_color(0x50, 0x45, 0x9B);
    int16_t pink = new_custom_color(0xA0, 0x57, 0xA3);
    init_pair(COLOR_PAIR_ID_BLACK, black, black);
    init_pair(COLOR_PAIR_ID_DARK_GREY, dark_grey, black);
    init_pair(COLOR_PAIR_ID_MID_GREY, mid_grey, black);
    init_pair(COLOR_PAIR_ID_LIGHT_GREY, light_grey, black);
    init_pair(COLOR_PAIR_ID_WHITE, white, black);
    init_pair(COLOR_PAIR_ID_DARK_RED, dark_red, black);
    init_pair(COLOR_PAIR_ID_LIGHT_RED, light_red, black);
    init_pair(COLOR_PAIR_ID_DARK_ORANGE, dark_orange, black);
    init_pair(COLOR_PAIR_ID_LIGHT_ORANGE, light_orange, black);
    init_pair(COLOR_PAIR_ID_YELLOW, yellow, black);
    init_pair(COLOR_PAIR_ID_LIGHT_GREEN, light_green, black);
    init_pair(COLOR_PAIR_ID_DARK_GREEN, dark_green, black);
    init_pair(COLOR_PAIR_ID_BLUE, blue, black);
    init_pair(COLOR_PAIR_ID_LIGHT_VIOLET, light_violet, black);
    init_pair(COLOR_PAIR_ID_DARK_VIOLET, dark_violet, black);
    init_pair(COLOR_PAIR_ID_PINK, pink, black);
}
void draw_char_ncurses(unsigned int x, unsigned int y, chtype value, color_pair_id_t color) {
    attr_on(COLOR_PAIR(color), NULL);
    mvaddch(y, x, value);
    attr_off(COLOR_PAIR(color), NULL);
}
void draw_string_ncurses(unsigned int x, unsigned int y, const char* value, color_pair_id_t color) {
    attr_on(COLOR_PAIR(color), NULL);
    mvaddstr(y, x, value);
    attr_off(COLOR_PAIR(color), NULL);
}
void clear_screen(color_pair_id_t color) {
    int x, y;
    for (x = 0; x < 80; x++) {
        for (y = 0; y < 24; y++) {
            draw_char_ncurses(x, y, ' ', color);
        }
    }
}
void draw_screen_map() {
    int8_t x, y;
    char viewport[21][80];
    color_pair_id_t colors[21][80];

    get_drawable_terrain_map(current_terrain_map, viewport, colors);
    get_drawable_trainer_map(current_trainer_map, viewport, colors);
    
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            draw_char_ncurses(x, y + 1, viewport[y][x], colors[y][x]);
        }
    }
    draw_string_ncurses(0, 0, TABLE_OVERWORLD_MESSAGES[overworld_message_id], COLOR_PAIR_ID_MID_GREY);
}
void draw_screen_trainer_list() {
    int16_t i;
    int8_t y;
    char buffer[4];
    trainer_t *current;
    color_pair_id_t color;

    i = trainer_list_scroll;

    for (y = 3; y < 19; y++) {
        draw_string_ncurses(22, y, "                                    ", COLOR_PAIR_ID_BLACK);
    }
    draw_char_ncurses(22, 3, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    draw_char_ncurses(22, 18, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    draw_char_ncurses(57, 18, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    draw_char_ncurses(57, 3, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    draw_string_ncurses(29, 4, "Trainers in the Locale", COLOR_PAIR_ID_WHITE);
    draw_string_ncurses(30, 17, "Press [esc] to Close", COLOR_PAIR_ID_LIGHT_GREY);

    y = 6;
    while (i < 10 + trainer_list_scroll && i < current_trainer_map->num_trainers) {
        current = current_trainer_map->turn_order_nodes[i + 1].trainer;
        color = current->defeated ? COLOR_PAIR_ID_MID_GREY : COLOR_PAIR_ID_WHITE;
        draw_string_ncurses(24, y, TABLE_TRAINER_TITLES[current->type - 1], color);
        draw_char_ncurses(33, y, TABLE_TRAINER_CHARACTER[current->type], color);
        draw_char_ncurses(34, y, ':', color);
        snprintf(buffer, sizeof (buffer), "%2d", abs(world.pc->y - current->y));
        draw_string_ncurses(36, y, buffer, color);
        snprintf(buffer, sizeof (buffer), "%2d", abs(world.pc->x - current->x));
        draw_string_ncurses(49, y, buffer, color);
        draw_string_ncurses(39, y, world.pc->y - current->y >= 0 ? "North and" : "South and", color);
        draw_string_ncurses(52, y, world.pc->x - current->x <= 0 ? "East" : "West", color);
        i++;
        y++;
    }
}
void draw_border() {
    int8_t i;
    for (i = 1; i < 79; i++) {
        draw_char_ncurses(i, 0, ACS_HLINE, COLOR_PAIR_ID_DARK_GREY);
        draw_char_ncurses(i, 23, ACS_HLINE, COLOR_PAIR_ID_DARK_GREY);
    }
    for (i = 1; i < 23; i++) {
        draw_char_ncurses(0, i, ACS_VLINE, COLOR_PAIR_ID_DARK_GREY);
        draw_char_ncurses(79, i, ACS_VLINE, COLOR_PAIR_ID_DARK_GREY);
    }
    draw_char_ncurses(0, 0, ACS_ULCORNER, COLOR_PAIR_ID_DARK_GREY);
    draw_char_ncurses(0, 23, ACS_LLCORNER, COLOR_PAIR_ID_DARK_GREY);
    draw_char_ncurses(79, 23, ACS_LRCORNER, COLOR_PAIR_ID_DARK_GREY);
    draw_char_ncurses(79, 0, ACS_URCORNER, COLOR_PAIR_ID_DARK_GREY);
}
void draw_screen_center() {
    draw_border();
    draw_string_ncurses(25, 1, "Welcome to the Pokemon Center!", COLOR_PAIR_ID_WHITE);
    draw_string_ncurses(1, 22, "Press [<] to Leave.", COLOR_PAIR_ID_LIGHT_GREY);
}
void draw_screen_market() {
    draw_border();
    draw_string_ncurses(28, 1, "Welcome to the PokeMart!", COLOR_PAIR_ID_WHITE);
    draw_string_ncurses(1, 22, "Press [<] to Leave.", COLOR_PAIR_ID_LIGHT_GREY);
}
void draw_screen_battle() {
    draw_string_ncurses(1, 1, "Placeholder Screen for Battles...", COLOR_PAIR_ID_MID_GREY);
    draw_string_ncurses(1, 2, "For now, just press [esc] to win the encounter.", COLOR_PAIR_ID_LIGHT_GREY);
}
void do_screen_transition_spiral() {
    int8_t i, top, bottom, left, right;
    top = left = 0;
    bottom = 23;
    right = 79;
    while (top <= bottom && left <= right) {
        for (i = left; i <= right; i++) {
            draw_char_ncurses(i, top, ' ', COLOR_PAIR_ID_BLACK);
            refresh();
            usleep(250);
        }
        top++;
        for (i = top; i <= bottom; i++) {
            draw_char_ncurses(right, i, ' ', COLOR_PAIR_ID_BLACK);
            refresh();
            usleep(250);
        }
        right--;
        if (top <= bottom) {
            for (i = right; i >= left; i--) {
                draw_char_ncurses(i, bottom, ' ', COLOR_PAIR_ID_BLACK);
                refresh();
                usleep(259);
            }
            bottom--;
        }
        if (left <= right) {
            for (i = bottom; i >= top; i--) {
                draw_char_ncurses(left, i, ' ', COLOR_PAIR_ID_BLACK);
                refresh();
                usleep(250);
            }
            left++;
        }
    }
}
void do_screen_transition_slide() {
    int8_t x, y;
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 80; x++) {
            draw_char_ncurses(x, y, ' ', COLOR_PAIR_ID_BLACK);
        }
        refresh();
        usleep(12500);
    }
}

const void (*TABLE_FUNCS_DRAWING[GAME_STATE_MAX])(void) = {
    draw_screen_map,
    draw_screen_trainer_list,
    draw_screen_center,
    draw_screen_market,
    draw_screen_battle
};

/// Processing ////////////////////////////////////////////////////////////////////////////////////////////////////////////
int get_input() {
    int input;
    input = getch();
    if (input == 'q') {
        flag_has_quit = true;
    }
    return input;
}
void change_game_state(game_state_t new_state) {
    if (!(new_state == GAME_STATE_TRAINER_LIST || current_game_state == GAME_STATE_TRAINER_LIST)) {
        // do a transition
        if (new_state == GAME_STATE_BATTLE || current_game_state == GAME_STATE_BATTLE) {
            do_screen_transition_spiral();
        }
        else {
            do_screen_transition_slide();
        }
    }
    else {
        trainer_list_scroll = 0;
    }
    current_game_state = new_state;
}
int8_t get_offset_from_direction(int8_t d) {
    switch(d) {
    case 0:
        return -81;
    case 1:
        return -80;
    case 2:
        return -79;
    case 3:
        return 1;
    case 4:
        return 81;
    case 5:
        return 80;
    case 6:
        return 79;
    case 7:
        return -1;
    }
    return 0;
}
#define PLAYER_MOVE(offset) { \
    if (!current_trainer_map->map[pos + (offset)]) { \
        if (TABLE_TRAVEL_COST[TRAVEL_TYPE_PC][current_terrain_map->tiles[pos + (offset)]] >= infty) { \
            x = 0; \
            overworld_message_id = 8; \
        } \
        else { \
            move_to = pos + (offset); \
        } \
    } \
    else { \
        x = 0; \
        opponent = current_trainer_map->map[pos + (offset)]; \
        if (opponent->defeated) { \
            overworld_message_id = opponent->type; \
        } \
        else { \
            change_game_state(GAME_STATE_BATTLE); \
        } \
    } \
}
#define TRAINER_START_BATTLE() { \
    opponent = turn_node_actor->trainer; \
    change_game_state(GAME_STATE_BATTLE); \
}
#define TRAINER_MOVE() { \
    x = TABLE_TRAVEL_COST[turn_node_actor->trainer->travel][current_terrain_map->tiles[move_to]]; \
    current_trainer_map->map[pos] = NULL; \
    current_trainer_map->map[move_to] = turn_node_actor->trainer; \
    turn_node_actor->trainer->y = move_to / 80; \
    turn_node_actor->trainer->x = move_to % 80; \
}
void process_screen_map() {
    int input;
    int8_t x;
    int16_t pos, move_to;
    int16_t *costs;
    node_turn_order_t *turn_node_actor;
    turn_node_actor = heap_remove_min(overworld_turn_queue);
    turn_node_actor->hn = NULL;
    overworld_message_id = 0;
    x = 10;
    costs = world.cost_map[turn_node_actor->trainer->travel];
    switch(turn_node_actor->trainer->type) {
        case TRAINER_TYPE_PLAYER:
            input = get_input();
            pos = VEC2IDX(turn_node_actor->trainer->x, turn_node_actor->trainer->y);
            move_to = -1;
            switch(input) {
            case '7':
            case 'y':
                PLAYER_MOVE(-81);
                break;
            case '8':
            case 'k':
            case 'w':
            case KEY_UP:
                PLAYER_MOVE(-80);
                break;
            case '9':
            case 'u':
                PLAYER_MOVE(-79);
                break;
            case '6':
            case 'l':
            case 'd':
            case KEY_RIGHT:
                PLAYER_MOVE(1);
                break;
            case '3':
            case 'n':
                PLAYER_MOVE(81);
                break;
            case '2':
            case 'j':
            case 's':
            case KEY_DOWN:
                PLAYER_MOVE(80);
                break;
            case '1':
            case 'b':
                PLAYER_MOVE(79);
                break;
            case '4':
            case 'h':
            case 'a':
            case KEY_LEFT:
                PLAYER_MOVE(-1);
                break;
            case '5':
            case ' ':
            case '.':
                move_to = pos;
                break;
            case '>':
                if (current_terrain_map->tiles[pos] == TILE_TYPE_CENTER) {
                    change_game_state(GAME_STATE_CENTER);
                    x = 0;
                    break;
                }
                else if (current_terrain_map->tiles[pos] == TILE_TYPE_MARKET) {
                    change_game_state(GAME_STATE_MARKET);
                    x = 0;
                    break;
                }
                else {
                    x = 0;
                    overworld_message_id = 7;
                }
                break;
            case 't':
                change_game_state(GAME_STATE_TRAINER_LIST);
                x = 0;
                break;
            default:
                x = 0;
                overworld_message_id = 7;
            }
            if (move_to >= 0) {
                TRAINER_MOVE();
                recompute_cost_maps_world_map(&world);
            }
            break;
        case TRAINER_TYPE_HIKER:
        case TRAINER_TYPE_RIVAL:
            if (turn_node_actor->trainer->defeated) {
                x = 127;
                break;
            }
            int16_t best_cost = infty;
            pos = VEC2IDX(turn_node_actor->trainer->x, turn_node_actor->trainer->y);
            move_to = pos;
            if (costs[pos - 81] < best_cost && (!current_trainer_map->map[pos - 81] || current_trainer_map->map[pos - 81]->type == TRAINER_TYPE_PLAYER)) {
                move_to = pos - 81;
                best_cost = costs[move_to];
            }
            if (costs[pos - 80] < best_cost && (!current_trainer_map->map[pos - 80] || current_trainer_map->map[pos - 80]->type == TRAINER_TYPE_PLAYER)) {
                move_to = pos - 80;
                best_cost = costs[move_to];
            }
            if (costs[pos - 79] < best_cost && (!current_trainer_map->map[pos - 79] || current_trainer_map->map[pos - 79]->type == TRAINER_TYPE_PLAYER)) {
                move_to = pos - 79;
                best_cost = costs[move_to];
            }
            if (costs[pos + 81] < best_cost && (!current_trainer_map->map[pos + 81] || current_trainer_map->map[pos + 81]->type == TRAINER_TYPE_PLAYER)) {
                move_to = pos + 81;
                best_cost = costs[move_to];
            }
            if (costs[pos + 80] < best_cost && (!current_trainer_map->map[pos + 80] || current_trainer_map->map[pos + 80]->type == TRAINER_TYPE_PLAYER)) {
                move_to = pos + 80;
                best_cost = costs[move_to];
            }
            if (costs[pos + 79] < best_cost && (!current_trainer_map->map[pos + 79] || current_trainer_map->map[pos + 79]->type == TRAINER_TYPE_PLAYER)) {
                move_to = pos + 79;
                best_cost = costs[move_to];
            }
            if (costs[pos - 1] < best_cost && (!current_trainer_map->map[pos - 1] || current_trainer_map->map[pos - 1]->type == TRAINER_TYPE_PLAYER)) {
                move_to = pos - 1;
                best_cost = costs[move_to];
            }
            if (costs[pos + 1] < best_cost && (!current_trainer_map->map[pos + 1] || current_trainer_map->map[pos + 1]->type == TRAINER_TYPE_PLAYER)) {
                move_to = pos + 1;
            }
            if (!current_trainer_map->map[move_to]) {
                TRAINER_MOVE();
            }
            else if (current_trainer_map->map[move_to]->type == TRAINER_TYPE_PLAYER && !turn_node_actor->trainer->defeated) {
                TRAINER_START_BATTLE();
            }
            break;
        case TRAINER_TYPE_PACER:
            if (turn_node_actor->trainer->d < 0) {
                turn_node_actor->trainer->d = rand() % 8;
            }
            pos = VEC2IDX(turn_node_actor->trainer->x, turn_node_actor->trainer->y);
            move_to = pos + get_offset_from_direction(turn_node_actor->trainer->d);
            if (TABLE_TRAVEL_COST[turn_node_actor->trainer->travel][current_terrain_map->tiles[move_to]] >= infty || (current_trainer_map->map[move_to] && current_trainer_map->map[move_to]->type != TRAINER_TYPE_PLAYER)) {
                turn_node_actor->trainer->d = (turn_node_actor->trainer->d + 4) % 8; // turn around
                move_to = pos + get_offset_from_direction(turn_node_actor->trainer->d);
            }
            if (TABLE_TRAVEL_COST[turn_node_actor->trainer->travel][current_terrain_map->tiles[move_to]] >= infty) {
                turn_node_actor->trainer->d = rand() % 8; // we spawned somewhere such that our chosen direction prevented movement
                break;
            }
            if (!current_trainer_map->map[move_to]) {
                TRAINER_MOVE();
            }
            else if (current_trainer_map->map[move_to]->type == TRAINER_TYPE_PLAYER && !turn_node_actor->trainer->defeated) {
                TRAINER_START_BATTLE();
            }
            break;
        case TRAINER_TYPE_EXPLORER:
            if (turn_node_actor->trainer->d < 0) {
                turn_node_actor->trainer->d = rand() % 8;
            }
            pos = VEC2IDX(turn_node_actor->trainer->x, turn_node_actor->trainer->y);
            move_to = pos + get_offset_from_direction(turn_node_actor->trainer->d);
            if (TABLE_TRAVEL_COST[turn_node_actor->trainer->travel][current_terrain_map->tiles[move_to]] >= infty || (current_trainer_map->map[move_to] && current_trainer_map->map[move_to]->type != TRAINER_TYPE_PLAYER)) {
                turn_node_actor->trainer->d = rand() % 8;
                break;
            }
            if (!current_trainer_map->map[move_to]) {
                TRAINER_MOVE();
            }
            else if (current_trainer_map->map[move_to]->type == TRAINER_TYPE_PLAYER && !turn_node_actor->trainer->defeated) {
                TRAINER_START_BATTLE();
            }
            break;
        case TRAINER_TYPE_WANDERER:
        if (turn_node_actor->trainer->d < 0) {
                turn_node_actor->trainer->d = rand() % 8;
            }
            pos = VEC2IDX(turn_node_actor->trainer->x, turn_node_actor->trainer->y);
            move_to = pos + get_offset_from_direction(turn_node_actor->trainer->d);
            if (TABLE_TRAVEL_COST[turn_node_actor->trainer->travel][current_terrain_map->tiles[move_to]] >= infty || current_terrain_map->tiles[pos] != current_terrain_map->tiles[move_to] || (current_trainer_map->map[move_to] && current_trainer_map->map[move_to]->type != TRAINER_TYPE_PLAYER)) {
                turn_node_actor->trainer->d = rand() % 8;
                break;
            }
            if (!current_trainer_map->map[move_to]) {
                TRAINER_MOVE();
            }
            else if (current_trainer_map->map[move_to]->type == TRAINER_TYPE_PLAYER && !turn_node_actor->trainer->defeated) {
                
                TRAINER_START_BATTLE();
            }
            break;
        case TRAINER_TYPE_SENTRY:
            x = 127;
            break;
        }
        //printf("T:%d + %d\n", turn_node_actor->time, x);
        turn_node_actor->time += (int32_t)(uint8_t)x;
        turn_node_actor->hn = heap_insert(overworld_turn_queue, turn_node_actor);
}
void process_screen_trainer_list() {
    int input;
    input = get_input();
    if (input == KEY_UP) {
        if (trainer_list_scroll > 0) {
            trainer_list_scroll--;
        }
    }
    else if (input == KEY_DOWN) {
        if (trainer_list_scroll + 10 < current_trainer_map->num_trainers) {
            trainer_list_scroll++;
        }
    }
    else if (input == 27) { // escape
        change_game_state(GAME_STATE_MAP);
    }
}
void process_screen_center() {
    int input;
    input = get_input();
    if (input == '<') {
        change_game_state(GAME_STATE_MAP);
    }
}
void process_screen_market() {
    int input;
    input = get_input();
    if (input == '<') {
        change_game_state(GAME_STATE_MAP);
    }
}
void process_screen_battle() {
    int input;
    input = get_input();
    if (input == 27) { // escape
        opponent->defeated = true;
        change_game_state(GAME_STATE_MAP);
    }
}

const void (*TABLE_FUNCS_PROCESS[GAME_STATE_MAX])(void) = {
    process_screen_map,
    process_screen_trainer_list,
    process_screen_center,
    process_screen_market,
    process_screen_battle
};

/// Main //////////////////////////////////////////////////////////////////////////////////////////////////////////////////
int main(int argc, char *argv[]) {
    srand(time(NULL));

    // initialize ncurses
    initscr();
    raw();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    start_color();
    init_color_pairs();
    clear_screen(COLOR_PAIR_ID_BLACK);

    current_game_state = GAME_STATE_MAP;
    flag_has_quit = false;

    init_world_map(&world);
    if (argc == 3) {
        if (!strcmp(argv[1], "--numtrainers")) {
            world.num_trainers_origin = (int16_t)(atoi(argv[2]) & 0x7FFF);
        }
    }
    if (world.num_trainers_origin > 1481) {
        world.num_trainers_origin = 1481;
    }

    if (get_board_world_map(&world, world.x, world.y, &current_terrain_map, &current_trainer_map)) {
        free_world_map(&world);
        return -1;
    }
    overworld_turn_queue = &(current_trainer_map->turn_order);
    recompute_cost_maps_world_map(&world);

    while (!flag_has_quit) {
        TABLE_FUNCS_DRAWING[current_game_state]();
        refresh();
        TABLE_FUNCS_PROCESS[current_game_state]();
    }

    free_world_map(&world);

    endwin();

    return 0;
}