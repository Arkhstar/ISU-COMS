#include "terrain.h"
#include "queue_vec2.h"

// determines the type of the provided tile t, and increments the
// relevant counter.
//
// Parameters:
//  - tile_type t:   the biome tile to count.
//  - int8_t *g:    a pointer to the counter for grass tiles.
//  - int8_t *p:    a pointer to the counter for plains tiles.
//  - int8_t *f:    a pointer to the counter for forest tiles.
//  - int8_t *w:    a pointer to the counter for water tiles.
//  - int8_t *m:    a pointer to the counter for mountain tiles.
//  - int8_t *e:    a pointer to the counter for empty, or
//      unassigned, tiles.
void count_terrain_tiles(tile_type t, int8_t *g, int8_t *p,
    int8_t *f, int8_t *w, int8_t *m, int8_t *e) {
    switch(t) {
    case TILE_GRASS: (*g)++; break;
    case TILE_PLAINS: (*p)++; break;
    case TILE_FOREST: (*f)++; break;
    case TILE_WATER: (*w)++; break;
    case TILE_MOUNTAIN: (*m)++; break;
    default: (*e)++;
    }
}

// determines the biome tile that should be assumed given the
// eight neighboring tiles, using a set of rules.
//
// Parameters:
//  - tile_type ul:  the north-western neighbor.
//  - tile_type uu:  the northern neighbor.
//  - tile_type ur:  the north-eastern neighbor.
//  - tile_type dl:  the south-western neighbor.
//  - tile_type dd:  the southern neighbor.
//  - tile_type dr:  the south-eastern neighbor.
//  - tile_type ll:  the western neighbor.
//  - tile_type rr:  the eastern neighbor.
//
// Returns:
//  - tile_type: the biome tile for the tile with the provided
//      neighboring tiles.
tile_type collapse_terrain_tile(tile_type ul, tile_type uu, tile_type ur,
    tile_type dl, tile_type dd, tile_type dr, tile_type ll, tile_type rr) {
    int8_t grass, plains, forests, water, mountains, empty;
    grass = plains = forests = water = mountains = empty = 0;

    count_terrain_tiles(uu, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(dd, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(ll, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(rr, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(ul, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(ur, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(dl, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(dr, &grass, &plains, &forests, &water, &mountains, &empty);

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

// draws the path tiles ('#') onto the terrain, using a pseudo-random
// walk. this creates more dynamic path structures, and also reduces
// logic for computing paths at borders and edges.
//
// Parameters:
//  - terrain *t:   a pointer to the terrain struct to write to.
//  - int8_t x: the starting x-coordinate for the path. note this is
//      not the same as the coordinate for the gate.
//  - int8_t y: the starting y-coordinate for the path. note this is
//      not the same as the coordinate for the gate.
//  - int8_t goal_x:    the target x-coordinate for the path.
//  - int8_t goal_y:    the target y-cooridnate for the path.
//  - uint64_t seed:     the seed used for random generation.
void draw_path(terrain *t, int8_t x, int8_t y, int8_t goal_x,
    int8_t goal_y, uint64_t seed) {
    uint64_t f;
    while ((x != goal_x || y != goal_y)) {
        t->tiles[y * 80 + x] = TILE_PATH;

        if (x != goal_x && y != goal_y) {
            if (seed & 1) {
                x += goal_x - x > 0 ? 1 : -1;
            }
            else {
                y += goal_y - y > 0 ? 1 : -1;
            }
        }
        else if (x != goal_x) {
            x += goal_x - x > 0 ? 1 : -1;
        }
        else {
             y += goal_y - y > 0 ? 1 : -1;
        }

        // lfsr our seed to randomize it over time, because lfsr is cool
        f = 0;
        f ^= (seed >> 8) & 1;
        f ^= (seed >> 6) & 1;
        f ^= (seed >> 5) & 1;
        f ^= (seed >> 4) & 1;
        seed = (seed >> 1) | (f << 3);
    }
    t->tiles[goal_y * 80 + goal_x] = TILE_PATH;
    return;
}

// draws the town, including the pokemon center and pokemart. a
// town consists of a circle of radius 3 filled with '.' and '#',
// alongside any buildings 'C' or 'M'.
//
// Parameters:
//  - terrain *t:   a pointer to the terrain struct to write to.
//  - int8_t origin_x:  the x-coordinate of the town's origin (that is,
//      the center of the town).
//  - int8_t origin_y:  the y-coordinate of the town's origin (that is,
//      the center of the town).
//  - uint64_t seed:     the seed used for random generation.
//  - bool center:  whether or not to draw a pokemon center.
//  - bool market:  whether or not to draw a pokemart.
void draw_town(terrain *t, int8_t origin_x, int8_t origin_y,
    uint64_t seed, bool center, bool market) {
    int8_t x, y;
    int16_t count, i, j;
    count = 0;
    for (x = origin_x - 3; x < origin_x + 4; x++) {
        for (y = origin_y - 3; y < origin_y + 4; y++) {
            if (x < 1 || x > 78 || y < 1 || y > 19 || t->tiles[y * 80 + x] == TILE_PATH) {
                continue;
            }
            if ((x - origin_x) * (x - origin_x) + (y - origin_y) * (y - origin_y) <= 9) {
                t->tiles[y * 80 + x] = TILE_PLAINS;
                if (!(seed % ++count)) {
                    i = y * 80 + x;
                }
                else if (count > 1 && !(seed % (count - 1))) {
                    j = y * 80 + x;
                    if (j == i) {
                        j = i;
                    }
                }
            }
        }
    }
    if (center) {
        t->tiles[i] = TILE_CENTER;
    }
    if (market) {
        t->tiles[j] = TILE_MARKET;
    }
    return;
}

// generate a map given a specific seed. Uses the 'seeding' method
// as described in class, taking some inspiration from WFC to
// transition between tile types. generating a map includes:
//  - generate the biome tiles.
//  - generating the paths.
//  - generating the buildings (center, mart).
//
// Parameters:
//  - terrain *t:   a pointer to the terrain struct to generate.
//  - uint64_t seed: the seed to use for random generation. expects
//      a 64-bit integer. this can be constructed by 'concatenating'
//      two 32-bit random numbers generated using rand().
//  - uint64_t world_seed:  the seed to use for random generation across
//      the entire game world instance. this allows for gates to be
//      randomly generated and synced across terrain maps.
//  - int16_t world_pos_x:  the x-coordinate of this terrain map in the world.
//  - int16_t world_pos_y:  the y-coordinate of this terrain map in the world.
//
// Returns:
//  - int:  success flag.
int generate_terrain(terrain *t, uint64_t seed, uint64_t world_seed,
    int16_t world_pos_x, int16_t world_pos_y) {
    int8_t x, y;
    int8_t n, e, s, w;
    int16_t tmp;
    queue_vec2 q;

    queue_vec2_init(&q);

    t->world_x = world_pos_x;
    t->world_y = world_pos_y;
    t->seed = seed;

    // --------------------- //
    // Generate Base Terrain //
    // --------------------- //
    
    // initialize our terrain, setting every tile to ' '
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
            t->tiles[y * 80 + x] = TILE_UNSET_NULL;
        }
    }

    // place initial seed for a mountain along the edge of the map   
    if (seed & 1) {
        y = (seed & 2) ? 1 : 19;
        x = ((seed >> 19) & 0x7F) % 78 + 1;
    }
    else {
        x = (seed & 2) ? 1 : 78;
        y = ((seed >> 19) & 0x7F) % 19 + 1;
    }
    t->tiles[y * 80 + x] = TILE_MOUNTAIN;
    queue_vec2_push(&q, x, y);

    // place initial seed for a forest near the center of the map
    x = ((seed >> 17) & 0x3F) % 39 + 39;
    y = ((seed >> 29) & 0x7F) % 15 + 5;
    t->tiles[y * 80 + x] = TILE_FOREST;
    queue_vec2_push(&q, x, y);

    // place initial seeds for required regions, and do this after
    // additional regions so they overwrite in case of collision
    x = (seed & 0x7F) % 78 + 1;
    y = ((seed >> 7) & 0x7F) % 19 + 1;
    t->tiles[y * 80 + x] = TILE_PLAINS;
    queue_vec2_push(&q, x, y);
    x = ((seed >> 14) & 0x7F) % 78 + 1;
    y = ((seed >> 21) & 0x7F) % 19 + 1;
    t->tiles[y * 80 + x] = TILE_GRASS;
    queue_vec2_push(&q, x, y);
    x = ((seed >> 28) & 0x7F) % 78 + 1;
    y = ((seed >> 35) & 0x7F) % 19 + 1;
    t->tiles[y * 80 + x] = TILE_WATER;
    queue_vec2_push(&q, x, y);
    x = ((seed >> 42) & 0x7F) % 78 + 1;
    y = ((seed >> 49) & 0x7F) % 19 + 1;
    t->tiles[y * 80 + x] = TILE_GRASS;
    queue_vec2_push(&q, x, y);
    x = ((seed >> 56) & 0x7F) % 78 + 1;
    y = ((seed >> 31) & 0x7F) % 19 + 1;
    t->tiles[y * 80 + x] = TILE_PLAINS;
    queue_vec2_push(&q, x, y);

    // fill out the board
    while (!queue_vec2_pop(&q, &x, &y)) {
        tmp = y * 80 + x;
        if (t->tiles[tmp] == TILE_UNSET_ENQUEUED) {
            t->tiles[tmp] = collapse_terrain_tile(t->tiles[tmp - 81],
                t->tiles[tmp - 80], t->tiles[tmp - 79], t->tiles[tmp + 79],
                t->tiles[tmp + 80], t->tiles[tmp + 81], t->tiles[tmp - 1],
                t->tiles[tmp + 1]);
        }

        if (x < 78 && t->tiles[tmp + 1] == TILE_UNSET_NULL) {
            t->tiles[tmp + 1] = TILE_UNSET_ENQUEUED;
            queue_vec2_push(&q, x + 1, y);
        }
        if (x > 1 && t->tiles[tmp - 1] == TILE_UNSET_NULL) {
            t->tiles[tmp - 1] = TILE_UNSET_ENQUEUED;
            queue_vec2_push(&q, x - 1, y);
        }
        if (y < 19 && t->tiles[tmp + 80] == TILE_UNSET_NULL) {
            t->tiles[tmp + 80] = TILE_UNSET_ENQUEUED;
            queue_vec2_push(&q, x, y + 1);
        }
        if (y > 1 && t->tiles[tmp - 80] == TILE_UNSET_NULL) {
            t->tiles[tmp - 80] = TILE_UNSET_ENQUEUED;
            queue_vec2_push(&q, x, y - 1);
        }
    }

    /*
    // fill in proper borders as '%'
    for (x = 0; x < 80; x++) {
        t->tiles[x] = '%';
        t->tiles[1600 + x] = '%';
    }
    for (y = 0; y < 21; y++) {
        tmp = y * 80;
        t->tiles[tmp] = '%';
        t->tiles[tmp + 79] = '%';
    }
    */

    queue_vec2_free(&q);

    // -------------- //
    // Generate Paths //
    // -------------- //
    
    // compute the gates depending on our worlds seed and our position
    n = ((world_seed ^ ((uint64_t)(world_pos_x) << 16 | (uint64_t)(world_pos_y - 1)))) % 78 + 1;
    s = ((world_seed ^ ((uint64_t)(world_pos_x) << 16 | (uint64_t)(world_pos_y)))) % 78 + 1;
    e = ((world_seed ^ ((uint64_t)(world_pos_x + 1) << 16 | (uint64_t)(world_pos_y)))) % 19 + 1;
    w = ((world_seed ^ ((uint64_t)(world_pos_x) << 16 | (uint64_t)(world_pos_y)))) % 19 + 1;

    y = (((seed << 2) ^ seed) & 0x7F) % 9 + 6;
    x = (((seed << 3) ^ seed) & 0x7F) % 66 + 7;

    // draw our paths from our gates to (x, y)
    // and do not draw a path nor gate if it would be on the border of the world
    if (world_pos_x > 0) {
        draw_path(t, 1, w, x, y, seed);
        t->tiles[w * 80] = TILE_GATE;
    }
    if (world_pos_x < 400) {
        draw_path(t, 78, e, x, y, seed);
        t->tiles[e * 80 + 79] = TILE_GATE;
    }
    if (world_pos_y > 0) {
        draw_path(t, n, 1, x, y, seed);
        t->tiles[n] = TILE_GATE;
    }
    if (world_pos_y < 400) {
        draw_path(t, s, 19, x, y, seed);
        t->tiles[1600 + s] = TILE_GATE;
    }

    // ------------------ //
    // Generate Buildings //
    // ------------------ //

    if (world_pos_x == world_pos_y && world_pos_x == 200) {
        draw_town(t, x, y, seed >> 19, true, true);
    }
    else if (((seed >> 13) ^ seed) % 100 > (tmp = 50 - 45 * (abs(world_pos_x - 200) + abs(world_pos_y - 200)) / 200)) {
        if (((seed >> 27) ^ seed) % 100 > tmp) {
            draw_town(t, x, y, seed >> 19, true, true);
        }
        else {
            draw_town(t,x, y, seed >> 19, (seed & 128) == 0, (seed & 128) != 0);
        }
    }

    return 0;
}

// converts the terrain tiles into an array of 1680 characters,
// which are then placed into the str parameter.
//
// Parameters:
//  - terrain *t:   the terrain map to read tiles from.
//  - char *str:    the character array to write to.
void get_terrain_as_chars(terrain *t, char *str) {
    int8_t x, y;
    int16_t tmp;
    for (x = 0; x < 80; x++) {
        for (y = 0; y < 21; y++) {
            tmp = y * 80 + x;
            switch (t->tiles[tmp]) {
            case TILE_BORDER:
            case TILE_MOUNTAIN:
                *(str + tmp) = '%';
                break;
            case TILE_PLAINS:
                *(str + tmp) = '.';
                break;
            case TILE_GRASS:
                *(str + tmp) = ':';
                break;
            case TILE_FOREST:
                *(str + tmp) = '^';
                break;
            case TILE_WATER:
                *(str + tmp) = '~';
                break;
            case TILE_PATH:
            case TILE_GATE:
                *(str + tmp) = '#';
                break;
            case TILE_CENTER:
                *(str + tmp) = 'C';
                break;
            case TILE_MARKET:
                *(str + tmp) = 'M';
                break;
            default:
                *(str + tmp) = '+'; // debug char, something went wrong
            }
        }
    }
    return;
}