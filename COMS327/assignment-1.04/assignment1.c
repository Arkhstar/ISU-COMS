#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <limits.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

#include "heap.h"

/// Macros ////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define VEC2IDX(x, y) (y * 80 + x)

/// Enums /////////////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef enum travel_type {
    TRAVEL_TYPE_PC, // 0
    TRAVEL_TYPE_HIKER,
    TRAVEL_TYPE_LAND,
    TRAVEL_TYPE_WATER
} travel_type_t;

typedef enum trainer_type {
    TRAINER_PLAYER, // 0
    TRAINER_HIKER,
    TRAINER_RIVAL,
    TRAINER_PACER,
    TRAINER_WANDERER,
    TRAINER_SENTRY,
    TRAINER_EXPLORER
} trainer_type_t;

typedef enum tile_type {
    TILE_UNSET_NULL = -2,
    TILE_UNSET_ENQUEUED,
    TILE_BORDER, // 0
    TILE_PLAINS,
    TILE_GRASS,
    TILE_FOREST,
    TILE_WATER,
    TILE_MOUNTAIN,
    TILE_PATH,
    TILE_GATE,
    TILE_CENTER,
    TILE_MARKET
} tile_type_t;

/// Look-Up Tables ////////////////////////////////////////////////////////////////////////////////////////////////////////

const int16_t TRAVEL_TIME_TABLE[4][10] = {
    /*                 Border     Plains      Grass     Forest      Water   Mountain       Path       Gate     Center     Market */
    /* PC      */ { INT16_MAX,        10,        20, INT16_MAX, INT16_MAX, INT16_MAX,        10,        10,        10,        10 },
    /* Hiker   */ { INT16_MAX,        10,        15,        15, INT16_MAX,        15,        10, INT16_MAX,        50,        50 },
    /* Rival   */ { INT16_MAX,        10,        20, INT16_MAX, INT16_MAX, INT16_MAX,        10, INT16_MAX,        50,        50 },
    /* Swimmer */ { INT16_MAX, INT16_MAX, INT16_MAX, INT16_MAX,         7, INT16_MAX, INT16_MAX, INT16_MAX, INT16_MAX, INT16_MAX }
};
const char TRAINER_SYMBOL_TABLE[7] = {
    /* PC       */ '@',
    /* Hiker    */ 'h',
    /* Rival    */ 'r',
    /* Pacer    */ 'p',
    /* Wanderer */ 'w',
    /* Sentry   */ 's',
    /* Explorer */ 'e'
};

/// Structs ///////////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct queue_vec2_item {
    struct queue_vec2_item *next;
    int8_t x, y;
} queue_vec2_item_t;

typedef struct queue_vec2 {
    queue_vec2_item_t *front, *back;
} queue_vec2_t;

typedef struct trainer {
    int8_t x, y, d;
    int16_t idx;
    trainer_type_t trnr;
    travel_type_t trvl;
} trainer_t;

typedef struct npc_pathfind_node {
    heap_node_t *hn;
    int16_t d;
    int8_t x, y;
} npc_pathfind_node_t;

typedef struct turn_order_node {
    heap_node_t *hn;
    int32_t time;
    trainer_t *t;
} turn_order_node_t;

typedef struct terrain_map {
    tile_type_t tiles[1680];
    trainer_t *trainers_map[1680];
    int16_t world_x, world_y, num_trainers;
    uint64_t seed;
    heap_t turn_order;
    turn_order_node_t *turn_order_nodes;
} terrain_map_t;

typedef struct world_map {
    terrain_map_t *boards[401][401];
    int16_t x, y, num_trainers_origin;
    uint64_t seed;
    trainer_t *pc;
    int16_t cost_map[4][1680];
} world_map_t;

/// "Methods" /////////////////////////////////////////////////////////////////////////////////////////////////////////////

void queue_vec2_init(queue_vec2_t *q) {
    q->back = q->front = NULL;
    return;
}
void queue_vec2_free(queue_vec2_t *q) {
    queue_vec2_item_t *tmp;
    while (q->front) {
        tmp = q->front;
        q->front = q->front->next;
        free(tmp);
    }
    return;
}
int queue_vec2_push(queue_vec2_t *q, const int8_t x, const int8_t y) {
    queue_vec2_item_t *tmp;
    if (!(tmp = malloc(sizeof (*tmp)))) {
        return -1;
    }
    tmp->x = x;
    tmp->y = y;
    tmp->next = NULL;
    if (!q->back) {
        q->front = tmp;
    }
    else {
        q->back->next = tmp;
    }
    q->back = tmp;
    return 0;
}
int queue_vec2_pop(queue_vec2_t *q, int8_t *x, int8_t *y) {
    queue_vec2_item_t *tmp;
    if (!q->front) {
        return -1;
    }
    *x = q->front->x;
    *y = q->front->y;
    tmp = q->front;
    q->front = q->front->next;
    free(tmp);
    return 0;
}

int32_t cmp_npc_pathfind(const void *k, const void *w) {
    return (int32_t)((npc_pathfind_node_t *)k)->d - (int32_t)((npc_pathfind_node_t *)w)->d;
}
int32_t cmp_turn_order(const void *k, const void *w) {
    turn_order_node_t *ck = (turn_order_node_t *)k;
    turn_order_node_t *cw = (turn_order_node_t *)w;
    if (ck->time == cw->time) {
        return (int32_t)(ck->t->idx - cw->t->idx);
    }
    return ck->time - cw->time;
}

int get_random_map_position(terrain_map_t *t, uint64_t s, bool can_be_water, int8_t *x, int8_t *y, tile_type_t *tile) {
    int16_t i, tmp;
    int8_t tx, ty;
    tx = ((s << 13) ^ s) % 78 + 1;
    ty = ((s >> 7) ^ s) % 19 + 1;
    for (i = 0; i < 1482; i++) {
        tmp = VEC2IDX(tx, ty);
        if (!t->trainers_map[tmp]) {
            if ((t->tiles[tmp] != TILE_WATER || can_be_water)) {
                *x = tx;
                *y = ty;
                if (tile) {
                    *tile = t->tiles[tmp];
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
    return 1;
}
void trainer_init(trainer_t *trnr, int8_t bx, int8_t by, int16_t serial, trainer_type_t type, travel_type_t travel, terrain_map_t *terr) {
    trnr->x = bx;
    trnr->y = by;
    trnr->idx = serial;
    trnr->trnr = type;
    trnr->trvl = travel;
    trnr->d = -1;
    terr->trainers_map[VEC2IDX(bx, by)] = trnr;
}

void terrain_map_count_neighbors(tile_type_t t, int8_t *g, int8_t *p, int8_t *f, int8_t *w, int8_t *m, int8_t *e) {
    switch(t) {
    case TILE_GRASS:
        (*g)++;
        break;
    case TILE_PLAINS:
        (*p)++;
        break;
    case TILE_FOREST:
        (*f)++;
    case TILE_WATER:
        (*w)++;
    case TILE_MOUNTAIN:
        (*m)++;
    default:
        (*e)++;
    }
    return;
}
tile_type_t terrain_map_collapse_tile(tile_type_t ul, tile_type_t uu, tile_type_t ur, tile_type_t dl, tile_type_t dd, tile_type_t dr, tile_type_t ll, tile_type_t rr) {
    int8_t grass, plains, forests, water, mountains, empty;
    grass = plains = forests = water = mountains = empty = 0;
    terrain_map_count_neighbors(uu, &grass, &plains, &forests, &water, &mountains, &empty);
    terrain_map_count_neighbors(dd, &grass, &plains, &forests, &water, &mountains, &empty);
    terrain_map_count_neighbors(ll, &grass, &plains, &forests, &water, &mountains, &empty);
    terrain_map_count_neighbors(rr, &grass, &plains, &forests, &water, &mountains, &empty);
    terrain_map_count_neighbors(ul, &grass, &plains, &forests, &water, &mountains, &empty);
    terrain_map_count_neighbors(ur, &grass, &plains, &forests, &water, &mountains, &empty);
    terrain_map_count_neighbors(dl, &grass, &plains, &forests, &water, &mountains, &empty);
    terrain_map_count_neighbors(dr, &grass, &plains, &forests, &water, &mountains, &empty);

    if (empty >= 7) {
        if (grass) { return TILE_GRASS; }
        if (plains) { return TILE_PLAINS; }
        if (forests) { return TILE_FOREST; }
        if (water) { return TILE_WATER; }
        if (mountains) { return TILE_MOUNTAIN; }
    }
    else if (empty == 6) {
        if (grass) { return TILE_GRASS; }
        if (plains) { return TILE_PLAINS; }
        if (water) { return TILE_WATER; }
    }

    if (water >= 3) {
        if (mountains > 0 || plains > 0) { return TILE_PLAINS; }
        return TILE_WATER;
    }
    else if (water > 0) {
        if (mountains > 0) { return TILE_PLAINS; }
        return TILE_GRASS;
    }

    if (mountains >= 3) { return TILE_MOUNTAIN; }
    else if (mountains > 0) {
        if (plains > 0) { return TILE_PLAINS; }
        if (grass > 0 || forests > 0) { return TILE_GRASS; }
    }

    if (forests >= 3) { return TILE_FOREST; }
    else if (forests == 2) { return TILE_GRASS; }
    else if (forests == 1) {
        if (grass > 0) { return TILE_FOREST; }
        if (plains > 0) { return TILE_GRASS; }
    }

    if (grass > 0 && plains > 0) { return TILE_GRASS; }
    if (grass >= 3) { return TILE_GRASS; }
    if (plains >= 3) { return TILE_PLAINS; }

    return TILE_PLAINS;
}
void terrain_map_draw_path(terrain_map_t *t, int8_t x, int8_t y, int8_t gx, int8_t gy, uint64_t seed) {
    uint64_t f;
    while (x != gx || y != gy) {
        t->tiles[VEC2IDX(x, y)] = TILE_PATH;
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
    t->tiles[VEC2IDX(gx, gy)] = TILE_PATH;
    return;
}
void terrain_map_draw_town(terrain_map_t *t, int8_t ox, int8_t oy, uint64_t seed, bool c, bool m) {
    int8_t x, y;
    int16_t count, i, j;
    count = 0;
    for (x = ox - 3; x < ox + 4; x++) {
        for (y = oy - 3; y < oy + 4; y++) {
            if (x < 1 || x > 78 || y < 1 || y > 19 || t->tiles[VEC2IDX(x, y)] == TILE_PATH) {
                continue;
            }
            if ((x - ox) * (x - ox) + (y - oy) * (y - oy) <= 9) {
                t->tiles[VEC2IDX(x, y)] = TILE_PLAINS;
                if (!(seed % ++count)) {
                    i = VEC2IDX(x, y);
                }
                else if (count > 1 && !(seed % (count - 1))) {
                    j = VEC2IDX(x, y);
                }
            }
        }
    }
    if (c) {
        t->tiles[i] = TILE_CENTER;
    }
    if (m) {
        t->tiles[j] = TILE_MARKET;
    }
    return;
}
int terrain_map_init(terrain_map_t *t, uint64_t seed, uint64_t wseed, int16_t wx, int16_t wy, int16_t ntrainers, int8_t pcx, int8_t pcy) {
    int8_t x, y, n, e, s, w;
    int16_t tmp;

    queue_vec2_t q;
    queue_vec2_init(&q);

    t->world_x = wx;
    t->world_y = wy;
    t->num_trainers = ntrainers;
    t->seed = seed;
    if (!(t->turn_order_nodes = calloc(ntrainers + 1, sizeof (turn_order_node_t)))) {
        queue_vec2_free(&q);
        return 2;
    }

    /// Generate Terrain /////////////////////////////////////

    // initialize tiles
    for (x = 0; x < 80; x++) {
        t->tiles[x] = TILE_BORDER;
        t->tiles[1600 + x] = TILE_BORDER;
    }
    for (y = 0; y < 21; y++) {
        tmp = y * 80;
        t->tiles[tmp] = TILE_BORDER;
        t->tiles[tmp + 79] = TILE_BORDER;
    }
    for (y = 1; y < 20; y++) {
        for (x = 1; x < 79; x++) {
            t->tiles[VEC2IDX(x, y)] = TILE_UNSET_NULL;
        }
    }

    // seed mountain
    if (seed & 1) {
        y = (seed & 2) ? 1 : 19;
        x = ((seed >> 19) & 0x7F) % 78 + 1;
    }
    else {
        x = (seed & 2) ? 1 : 78;
        y = ((seed >> 19) & 0x7F) % 19 + 1;
    }
    t->tiles[VEC2IDX(x, y)] = TILE_MOUNTAIN;
    if (queue_vec2_push(&q, x, y)) {
        goto terrain_map_init_fail;
    }

    // seed forest
    x = ((seed >> 17) & 0x3F) % 39 + 39;
    y = ((seed > 29) & 0x7F) % 15 + 5;
    t->tiles[VEC2IDX(x, y)] = TILE_FOREST;
    if (queue_vec2_push(&q, x, y)) {
        goto terrain_map_init_fail;
    }

    // seed required regions
    x = (seed & 0x7F) % 78 + 1;
    y = ((seed >> 7) & 0x7F) % 19 + 1;
    t->tiles[VEC2IDX(x, y)] = TILE_PLAINS;
    if (queue_vec2_push(&q, x, y)) {
        goto terrain_map_init_fail;
    }
    x = ((seed >> 14) & 0x7F) % 78 + 1;
    y = ((seed >> 21) & 0x7F) % 19 + 1;
    t->tiles[VEC2IDX(x, y)] = TILE_GRASS;
    if (queue_vec2_push(&q, x, y)) {
        goto terrain_map_init_fail;
    }
    x = ((seed >> 28) & 0x7F) % 78 + 1;
    y = ((seed >> 35) & 0x7F) % 19 + 1;
    t->tiles[VEC2IDX(x, y)] = TILE_WATER;
    if (queue_vec2_push(&q, x, y)) {
        goto terrain_map_init_fail;
    }
    x = ((seed >> 42) & 0x7F) % 78 + 1;
    y = ((seed >> 49) & 0x7F) % 19 + 1;
    t->tiles[VEC2IDX(x, y)] = TILE_GRASS;
    if (queue_vec2_push(&q, x, y)) {
        goto terrain_map_init_fail;
    }
    x = ((seed >> 56) & 0x7F) % 78 + 1;
    y = ((seed >> 31) & 0x7F) % 19 + 1;
    t->tiles[VEC2IDX(x, y)] = TILE_PLAINS;
    if (queue_vec2_push(&q, x, y)) {
        goto terrain_map_init_fail;
    }

    // fill board
    while (!queue_vec2_pop(&q, &x, &y)) {
        tmp = VEC2IDX(x, y);
        if (t->tiles[tmp] == TILE_UNSET_ENQUEUED) {
            t->tiles[tmp] = terrain_map_collapse_tile(t->tiles[tmp - 81],
                t->tiles[tmp - 80], t->tiles[tmp - 79], t->tiles[tmp + 79],
                t->tiles[tmp + 80], t->tiles[tmp + 81], t->tiles[tmp - 1],
                t->tiles[tmp + 1]);
        }
        if (x < 78 && t->tiles[tmp + 1] == TILE_UNSET_NULL) {
            t->tiles[tmp + 1] = TILE_UNSET_ENQUEUED;
            if (queue_vec2_push(&q, x + 1, y)) {
                goto terrain_map_init_fail;
            }
        }
        if (x > 1 && t->tiles[tmp - 1] == TILE_UNSET_NULL) {
            t->tiles[tmp - 1] = TILE_UNSET_ENQUEUED;
            if (queue_vec2_push(&q, x - 1, y)) {
                goto terrain_map_init_fail;
            }
        }
        if (y < 19 && t->tiles[tmp + 80] == TILE_UNSET_NULL) {
            t->tiles[tmp + 80] = TILE_UNSET_ENQUEUED;
            if (queue_vec2_push(&q, x, y + 1)) {
                goto terrain_map_init_fail;
            }
        }
        if (y > 1 && t->tiles[tmp - 80] == TILE_UNSET_NULL) {
            t->tiles[tmp - 80] = TILE_UNSET_ENQUEUED;
            if (queue_vec2_push(&q, x, y - 1)) {
                goto terrain_map_init_fail;
            }
        }
    }
    queue_vec2_free(&q);

    /// Generate Paths ///////////////////////////////////////

    n = ((wseed ^ ((uint64_t)(wx) << 16 | (uint64_t)(wy - 1)))) % 78 + 1;
    s = ((wseed ^ ((uint64_t)(wx) << 16 | (uint64_t)(wy)))) % 78 + 1;
    e = ((wseed ^ ((uint64_t)(wx + 1) << 16 | (uint64_t)(wy)))) % 19 + 1;
    w = ((wseed ^ ((uint64_t)(wx) << 16 | (uint64_t)(wy)))) % 19 + 1;

    y = (((seed << 2) ^ seed) & 0x7F) % 9 + 6;
    x = (((seed << 3) ^ seed) & 0x7F) % 66 + 7;

    if (wx > 0) {
        terrain_map_draw_path(t, 1, w, x, y, seed);
        t->tiles[w * 80] = TILE_GATE;
    }
    if (wx < 400) {
        terrain_map_draw_path(t, 78, e, x, y, seed);
        t->tiles[e * 80 + 79] = TILE_GATE;
    }
    if (wy > 0) {
        terrain_map_draw_path(t, n, 1, x, y, seed);
        t->tiles[n] = TILE_GATE;
    }
    if (wy < 400) {
        terrain_map_draw_path(t, s, 19, x, y, seed);
        t->tiles[1600 + s] = TILE_GATE;
    }

    /// Generate Buildings ///////////////////////////////////

    if (wx == wy && wx == 200) {
        terrain_map_draw_town(t, x, y, seed >> 19, true, true);
    }
    else if (((seed >> 13) ^ seed) % 100 > (tmp = 50 - 45 * (abs(wx - 200) + abs(wy - 200)) / 200)) {
        if (((seed >> 27) ^ seed) % 100 > tmp) {
            terrain_map_draw_town(t, x, y, seed >> 19, true, true);
        }
        else {
            terrain_map_draw_town(t,x, y, seed >> 19, (seed & 128) == 0, (seed & 128) != 0);
        }
    }

    /// Generate Characters //////////////////////////////////
    uint64_t tseed = t->seed;
    heap_init(&(t->turn_order), cmp_turn_order, NULL);

    for (tmp = 0; tmp < 1680; tmp++) {
        t->trainers_map[tmp] = NULL;
    }

    if (!(t->turn_order_nodes[0].t = malloc(sizeof (trainer_t)))) {
        goto terrain_map_init_fail;
    }
    trainer_init(
        t->turn_order_nodes[0].t,
        pcx > 0 && pcx < 79 ? pcx : (((seed << 3) ^ seed) & 0x7F) % 66 + 7,
        pcy > 0 && pcy < 19 ? pcy : (((seed << 2) ^ seed) & 0x7F) % 9 + 6,
        0,
        TRAINER_PLAYER,
        TRAVEL_TYPE_PC,
        t
    );
    t->turn_order_nodes[0].hn = heap_insert(&(t->turn_order), &(t->turn_order_nodes[0]));
    tseed ^= tseed << 13;
    tseed ^= tseed >> 7;
    tseed ^= tseed << 16;
    if (ntrainers > 0) {
        if (!(t->turn_order_nodes[1].t = malloc(sizeof (trainer_t)))) {
            return -1;
        }
        if (ntrainers > 1) {
            if (!(t->turn_order_nodes[2].t = malloc(sizeof (trainer_t)))) {
                return -1;
            }
            get_random_map_position(t, tseed, false, &x, &y, NULL);
            trainer_init(
                t->turn_order_nodes[1].t,
                x,
                y,
                1,
                TRAINER_HIKER,
                TRAVEL_TYPE_HIKER,
                t
            );
            t->turn_order_nodes[1].hn = heap_insert(&(t->turn_order), &(t->turn_order_nodes[1]));
            tseed ^= tseed << 13;
            tseed ^= tseed >> 7;
            tseed ^= tseed << 16;
            get_random_map_position(t, tseed, false, &x, &y, NULL);
            trainer_init(
                t->turn_order_nodes[2].t,
                x,
                y,
                2,
                TRAINER_RIVAL,
                TRAVEL_TYPE_LAND,
                t
            );
            t->turn_order_nodes[2].hn = heap_insert(&(t->turn_order), &(t->turn_order_nodes[2]));
            tseed ^= tseed << 13;
            tseed ^= tseed >> 7;
            tseed ^= tseed << 16;
            tile_type_t requested_tile_type;
            for (tmp = 3; tmp <= ntrainers; tmp++) {
                if (!(t->turn_order_nodes[tmp].t = malloc(sizeof (trainer_t)))) {
                    return -1;
                }
                get_random_map_position(t, tseed, true, &x, &y, &requested_tile_type);
                trainer_type_t requested_trainer_type;
                requested_trainer_type = ((requested_tile_type == TILE_FOREST || requested_tile_type == TILE_MOUNTAIN) ? TRAINER_HIKER :
                    (requested_tile_type == TILE_WATER ? (tseed & 1 ? TRAINER_PACER : TRAINER_WANDERER) :
                        ((tseed >> 13) % 5 + 2))
                );
                trainer_init(
                    t->turn_order_nodes[tmp].t,
                    x,
                    y,
                    tmp,
                    requested_trainer_type,
                    requested_trainer_type == TRAINER_HIKER ? TRAVEL_TYPE_HIKER : (requested_tile_type == TILE_WATER ? TRAVEL_TYPE_WATER : TRAVEL_TYPE_LAND),
                    t
                );
                t->turn_order_nodes[tmp].hn = heap_insert(&(t->turn_order), &(t->turn_order_nodes[tmp]));
                tseed ^= tseed << 13;
                tseed ^= tseed >> 7;
                tseed ^= tseed << 16;
            }
        }
        else {
            get_random_map_position(t, tseed, false, &x, &y, NULL);
            trainer_init(
                t->turn_order_nodes[1].t,
                x,
                y,
                1,
                seed & 23 ? TRAINER_HIKER : TRAINER_RIVAL,
                seed & 23 ? TRAVEL_TYPE_HIKER : TRAVEL_TYPE_LAND,
                t
            );
            t->turn_order_nodes[1].hn = heap_insert(&(t->turn_order), &(t->turn_order_nodes[1]));
        }
    }

    return 0;

    terrain_map_init_fail:
    queue_vec2_free(&q);
    return 1;
}
void terrain_map_free(terrain_map_t *terr) {
    int16_t i;
    heap_delete(&(terr->turn_order));
    if (terr->turn_order_nodes) {
        for (i = 0; i <= terr->num_trainers; i++) {
            if (terr->turn_order_nodes[i].t) {
                free(terr->turn_order_nodes[i].t);
            }
        }
        free(terr->turn_order_nodes);
        terr->turn_order_nodes = NULL;
    }
    return;
}
void terrain_map_get_as_chars(terrain_map_t *t, char *c) {
    int8_t x, y;
    int16_t tmp;
    for (x = 0; x < 80; x++) {
        for (y = 0; y < 21; y++) {
            tmp = VEC2IDX(x, y);
            switch (t->tiles[tmp]) {
            case TILE_BORDER:
            case TILE_MOUNTAIN:
                *(c + tmp) = '%';
                break;
            case TILE_PLAINS:
                *(c + tmp) = '.';
                break;
            case TILE_GRASS:
                *(c + tmp) = ':';
                break;
            case TILE_FOREST:
                *(c + tmp) = '^';
                break;
            case TILE_WATER:
                *(c + tmp) = '~';
                break;
            case TILE_PATH:
            case TILE_GATE:
                *(c + tmp) = '#';
                break;
            case TILE_CENTER:
                *(c + tmp) = 'C';
                break;
            case TILE_MARKET:
                *(c + tmp) = 'M';
                break;
            default:
                *(c + tmp) = '+'; // debug char, something went wrong
            }
        }
    }
    return;
}

void world_map_init(world_map_t *w) {
    int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            w->boards[x][y] = NULL;
        }
    }
    w->x = 200;
    w->y = 200;
    w->num_trainers_origin = 10; // some default value
    w->seed = ((uint64_t)rand() << 32) | (uint64_t)rand();
    return;
}
void world_map_free(world_map_t *w) {
    int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            if (w->boards[x][y]) {
                terrain_map_free(w->boards[x][y]);
                free(w->boards[x][y]);
                w->boards[x][y] = NULL;
            }
        }
    }
    return;
}
int world_map_get_board(world_map_t *w, int16_t x, int16_t y, terrain_map_t **t) {
    if (x < 0 || x >= 401 || y < 0 || y >= 401) {
        return 1;
    }
    int8_t pcx, pcy;
    if (!(w->boards[x][y])) {
        w->boards[x][y] = malloc(sizeof (terrain_map_t));
        if (!w->boards[x][y]) {
            return 2;
        }
        pcx = pcy = -1;
        if (terrain_map_init(w->boards[x][y], ((uint64_t)rand() << 32) | (uint64_t)rand(), w->seed, x, y, w->num_trainers_origin, pcx, pcy)) {
            terrain_map_free(w->boards[x][y]);
            return 3;
        }
    }
    if (t) {
        *t = w->boards[x][y];
    }
    w->pc = w->boards[x][y]->turn_order_nodes[0].t;
    return 0;
}
int world_map_get_as_chars(world_map_t *w, char *c) {
    int error;
    terrain_map_t *t;
    error = world_map_get_board(w, w->x, w->y, &t);
    if (error) {
        return error;
    }
    terrain_map_get_as_chars(t, c);
    return 0;
}

void get_npc_cost_map(world_map_t w, int8_t pcx, int8_t pcy, travel_type_t traveller, int16_t *map) {
    int8_t x, nx, y, ny;
    int16_t c;
    heap_t h;
    npc_pathfind_node_t nodes[21][80];
    npc_pathfind_node_t *cur;
    terrain_map_t *t;

    static const int DX[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
    static const int DY[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };

    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            nodes[y][x].d = INT16_MAX;
            nodes[y][x].x = x;
            nodes[y][x].y = y;
            nodes[y][x].hn = NULL;
        }
    }
    heap_init(&h, cmp_npc_pathfind, NULL);

    nodes[pcy][pcx].d = 0;
    nodes[pcy][pcx].hn = heap_insert(&h, &nodes[pcy][pcx]);

    while ((cur = heap_remove_min(&h))) {
        cur->hn = NULL;
        if (cur->d == INT16_MAX) {
            continue;
        }
        for (x = 0; x < 8; x++) {
            nx = cur->x + DX[x];
            ny = cur->y + DY[x];
            if (nx < 0 || nx >= 80 || ny < 0 || ny >= 21) {
                continue;
            }
            if (world_map_get_board(&w, w.x, w.y, &t)) {

            }
            c = TRAVEL_TIME_TABLE[traveller][t->tiles[VEC2IDX(nx, ny)]];
            if (c <= 0 || c >= INT16_MAX) {
                continue;
            }
            else {
                c += cur->d;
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
            *(map + VEC2IDX(x, y)) = nodes[y][x].d;
        }
    }
    return;
}
void print_npc_cost_map(int16_t *map, char label[]) {
    int8_t y, x;
    int16_t entry;
    printf("%s\n", label);
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            entry = *(map + VEC2IDX(x, y));
            if (entry > 16000) {
                printf(" --"); // infinity distance, impassable tile
            }
            else {
                printf(" %02d", entry % 100);
            }
        }
        printf("\n");
    }
    return;
}
void recompute_cost_maps(world_map_t *w) {
    get_npc_cost_map(*w, w->pc->x, w->pc->y, TRAVEL_TYPE_PC, w->cost_map[0]);
    get_npc_cost_map(*w, w->pc->x, w->pc->y, TRAVEL_TYPE_HIKER, w->cost_map[1]);
    get_npc_cost_map(*w, w->pc->x, w->pc->y, TRAVEL_TYPE_LAND, w->cost_map[2]);
    get_npc_cost_map(*w, w->pc->x, w->pc->y, TRAVEL_TYPE_WATER, w->cost_map[3]);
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

int set_viewport(world_map_t *w, char *viewport) {
    int error;
    int16_t i;
    terrain_map_t *terr;
    trainer_t *trnr;
    error = world_map_get_as_chars(w, viewport);
    if (error) {
        return error;
    }
    error = world_map_get_board(w, w->x, w->y, &terr);
    if (error) {
        return error;
    }
    for (i = 0; i <= terr->num_trainers; i++) {
        if (terr->turn_order_nodes && terr->turn_order_nodes[i].t) {
            trnr = terr->turn_order_nodes[i].t;
            viewport[VEC2IDX(trnr->x, trnr->y)] = TRAINER_SYMBOL_TABLE[trnr->trnr];
        }
    }
    return 0;
}

/// Main //////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int main(int argc, char *argv[]) {
    srand(time(NULL));

    world_map_t world;
    terrain_map_t *terrain;
    heap_t *turn_queue;
    turn_order_node_t *turn_node_actor;
    int8_t x, y;
    char viewport[1680];

    world_map_init(&world);

    if (argc == 3) {
        if (!strcmp(argv[1], "--numtrainers")) {
            world.num_trainers_origin = (uint16_t)(atoi(argv[2]) & 0xFFFF);
        }
    }
    if (world.num_trainers_origin > 1481) {
        // the maxmimum number of available spaces on any 80x21
        // board, when reserving a space for the PC, is 1481,
        // since no trainer can be placed on the perimeter
        world.num_trainers_origin = 1481;
    }

    if (world_map_get_board(&world, world.x, world.y, &terrain)) {
        world_map_free(&world);
        return 1;
    }
    turn_queue = &(terrain->turn_order);

    recompute_cost_maps(&world);

    //int generations;
    //for (generations = 0; generations < 20; generations++) {
    while (true) {
        /// Render /////////////////////////////////////////////////
        if (set_viewport(&world, viewport)) {
            world_map_free(&world);
            return 2;
        }
        printf("\n");
        for (y = 0; y < 21; y++) {
            for (x = 0; x < 80; x++) {
                printf("%c", viewport[VEC2IDX(x, y)]);
            }
            printf("\n");
        }
        printf("\n\n");

        /// Process ////////////////////////////////////////////////
        turn_node_actor = heap_remove_min(turn_queue);
        turn_node_actor->hn = NULL;
        x = 10;
        int16_t pos, move_to;
        int16_t *costs = world.cost_map[turn_node_actor->t->trvl];
        switch(turn_node_actor->t->trnr) {
        case TRAINER_PLAYER:
            // no driver yet
            recompute_cost_maps(&world);
            break;
        case TRAINER_HIKER:
        case TRAINER_RIVAL:
            int16_t best_cost = INT16_MAX;
            pos = VEC2IDX(turn_node_actor->t->x, turn_node_actor->t->y);
            move_to = pos;
            if (costs[pos - 81] < best_cost && !terrain->trainers_map[pos - 81]) {
                move_to = pos - 81;
                best_cost = costs[move_to];
            }
            if (costs[pos - 80] < best_cost && !terrain->trainers_map[pos - 80]) {
                move_to = pos - 80;
                best_cost = costs[move_to];
            }
            if (costs[pos - 79] < best_cost && !terrain->trainers_map[pos - 79]) {
                move_to = pos - 79;
                best_cost = costs[move_to];
            }
            if (costs[pos + 81] < best_cost && !terrain->trainers_map[pos + 81]) {
                move_to = pos + 81;
                best_cost = costs[move_to];
            }
            if (costs[pos + 80] < best_cost && !terrain->trainers_map[pos + 80]) {
                move_to = pos + 80;
                best_cost = costs[move_to];
            }
            if (costs[pos + 79] < best_cost && !terrain->trainers_map[pos + 79]) {
                move_to = pos + 79;
                best_cost = costs[move_to];
            }
            if (costs[pos - 1] < best_cost && !terrain->trainers_map[pos - 1]) {
                move_to = pos - 1;
                best_cost = costs[move_to];
            }
            if (costs[pos + 1] < best_cost && !terrain->trainers_map[pos + 1]) {
                move_to = pos + 1;
            }
            x = TRAVEL_TIME_TABLE[turn_node_actor->t->trvl][terrain->tiles[move_to]];
            terrain->trainers_map[pos] = NULL;
            terrain->trainers_map[move_to] = turn_node_actor->t;
            turn_node_actor->t->y = move_to / 80;
            turn_node_actor->t->x = move_to % 80;
            break;
        case TRAINER_PACER:
            if (turn_node_actor->t->d < 0) {
                turn_node_actor->t->d = rand() % 8;
            }
            pos = VEC2IDX(turn_node_actor->t->x, turn_node_actor->t->y);
            move_to = pos + get_offset_from_direction(turn_node_actor->t->d);
            if (TRAVEL_TIME_TABLE[turn_node_actor->t->trvl][terrain->tiles[move_to]] >= INT16_MAX || terrain->trainers_map[move_to]) {
                turn_node_actor->t->d = (turn_node_actor->t->d + 4) % 8; // turn around
                move_to = pos + get_offset_from_direction(turn_node_actor->t->d);
            }
            if (TRAVEL_TIME_TABLE[turn_node_actor->t->trvl][terrain->tiles[move_to]] >= INT16_MAX) {
                turn_node_actor->t->d = rand() % 8; // we spawned somewhere such that our chosen direction prevented movement
                break;
            }
            if (!terrain->trainers_map[move_to]) {
                x = TRAVEL_TIME_TABLE[turn_node_actor->t->trvl][terrain->tiles[move_to]];
                terrain->trainers_map[pos] = NULL;
                terrain->trainers_map[move_to] = turn_node_actor->t;
                turn_node_actor->t->y = move_to / 80;
                turn_node_actor->t->x = move_to % 80;
            }
            break;
        case TRAINER_EXPLORER:
            if (turn_node_actor->t->d < 0) {
                turn_node_actor->t->d = rand() % 8;
            }
            pos = VEC2IDX(turn_node_actor->t->x, turn_node_actor->t->y);
            move_to = pos + get_offset_from_direction(turn_node_actor->t->d);
            if (TRAVEL_TIME_TABLE[turn_node_actor->t->trvl][terrain->tiles[move_to]] >= INT16_MAX || terrain->trainers_map[move_to]) {
                turn_node_actor->t->d = rand() % 8;
                break;
            }
            x = TRAVEL_TIME_TABLE[turn_node_actor->t->trvl][terrain->tiles[move_to]];
            terrain->trainers_map[pos] = NULL;
            terrain->trainers_map[move_to] = turn_node_actor->t;
            turn_node_actor->t->y = move_to / 80;
            turn_node_actor->t->x = move_to % 80;
            break;
        case TRAINER_WANDERER:
        if (turn_node_actor->t->d < 0) {
                turn_node_actor->t->d = rand() % 8;
            }
            pos = VEC2IDX(turn_node_actor->t->x, turn_node_actor->t->y);
            move_to = pos + get_offset_from_direction(turn_node_actor->t->d);
            if (TRAVEL_TIME_TABLE[turn_node_actor->t->trvl][terrain->tiles[move_to]] >= INT16_MAX || terrain->tiles[pos] != terrain->tiles[move_to] || terrain->trainers_map[move_to]) {
                turn_node_actor->t->d = rand() % 8;
                break;
            }
            x = TRAVEL_TIME_TABLE[turn_node_actor->t->trvl][terrain->tiles[move_to]];
            terrain->trainers_map[pos] = NULL;
            terrain->trainers_map[move_to] = turn_node_actor->t;
            turn_node_actor->t->y = move_to / 80;
            turn_node_actor->t->x = move_to % 80;
            break;
        case TRAINER_SENTRY:
            x = 127;
            break;
        }
        //printf("T:%d + %d\n", turn_node_actor->time, x);
        turn_node_actor->time += (int32_t)(uint8_t)x;
        turn_node_actor->hn = heap_insert(turn_queue, turn_node_actor);
        usleep(250000);
    }

    world_map_free(&world);
    return 0;
}