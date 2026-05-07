#include "terrain.h"
#include "queue_vec2.h"

// determines the type of the provided tile t, and increments the
// relevant counter.
//
// Parameters:
//  - char t:   the biome tile character to count.
//  - int8_t *g:    a pointer to the counter for grass tiles.
//  - int8_t *p:    a pointer to the counter for plains tiles.
//  - int8_t *f:    a pointer to the counter for forest tiles.
//  - int8_t *w:    a pointer to the counter for water tiles.
//  - int8_t *m:    a pointer to the counter for mountain tiles.
//  - int8_t *e:    a pointer to the counter for empty, or
//      unassigned, tiles.
void count_terrain_tiles(const char t, int8_t *g, int8_t *p,
    int8_t *f, int8_t *w, int8_t *m, int8_t *e) {
    switch(t) {
    case ':': (*g)++; break;
    case '.': (*p)++; break;
    case '^': (*f)++; break;
    case '~': (*w)++; break;
    case '%': (*m)++; break;
    default: (*e)++;
    }
}

// determines the biome tile that should be assumed given the
// eight neighboring tiles, using a set of rules.
//
// Parameters:
//  - char ul:  the north-western neighbor.
//  - char uu:  the northern neighbor.
//  - char ur:  the north-eastern neighbor.
//  - char dl:  the south-western neighbor.
//  - char dd:  the southern neighbor.
//  - char dr:  the south-eastern neighbor.
//  - char ll:  the western neighbor.
//  - char rr:  the eastern neighbor.
//
// Returns:
//  - char: the biome tile character for the tile with the provided
//      neighboring tiles.
char collapse_terrain_tile(const char ul, const char uu, const char ur,
    const char dl, const char dd, const char dr, const char ll, const char rr) {
    int8_t grass, plains, forests, water, mountains, empty;
    grass = 0;
    plains = 0;
    forests = 0;
    water = 0;
    mountains = 0;
    empty = 0;

    count_terrain_tiles(uu, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(dd, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(ll, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(rr, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(ul, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(ur, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(dl, &grass, &plains, &forests, &water, &mountains, &empty);
    count_terrain_tiles(dr, &grass, &plains, &forests, &water, &mountains, &empty);

    if (empty >= 7) {
        if (grass) { return ':'; }
        if (plains) { return '.'; }
        if (forests) { return '^'; }
        if (water) { return '~'; }
        if (mountains) { return '%'; }
    }
    else if (empty == 6) {
        if (grass) { return ':'; }
        if (plains) { return '.'; }
        if (water) { return '~'; }
    }

    if (water >= 3) {
        if (mountains > 0 || plains > 0) { return '.'; }
        return '~';
    }
    else if (water > 0) {
        if (mountains > 0) { return '.'; }
        return ':';
    }

    if (mountains >= 3) { return '%'; }
    else if (mountains > 0) {
        if (plains > 0) { return '.'; }
        if (grass > 0 || forests > 0) { return ':'; }
    }

    if (forests >= 3) { return '^'; }
    else if (forests == 2) { return ':'; }
    else if (forests == 1) {
        if (grass > 0) { return '^'; }
        if (plains > 0) { return ':'; }
    }

    if (grass > 0 && plains > 0) { return ':'; }
    if (grass >= 3) { return ':'; }
    if (plains >= 3) { return '.'; }

    return '.';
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
//  - int64_t seed: The seed to use for random generation. Expects
//      a 64-bit integer. This can be constructed by 'concatenating'
//      two 32-bit random numbers generated using rand().
//
// Returns:
//  - int:  success flag.
int generate_terrain(terrain *t, int64_t seed) {
    int8_t x, y;
    int8_t n, e, s, w;
    int16_t tmp, i, j;
    int64_t count;
    queue_vec2 q;

    queue_vec2_init(&q);

    // --------------------- //
    // Generate Base Terrain //
    // --------------------- //
    
    // initialize our terrain, setting every tile to '\0'
    for (x = 0; x < 80; x++) {
        t->tiles[x] = '\1';
        t->tiles[1620 + x] = '\1';
    }
    for (y = 0; y < 21; y++) {
        tmp = y * 81;
        t->tiles[tmp] = '\1';
        t->tiles[tmp + 79] = '\1';
        t->tiles[tmp + 80] = '\n';
    }
    for (y = 1; y < 20; y++) {
        for (x = 1; x < 79; x++) {
            t->tiles[y * 81 + x] = ' ';
        }
    }
    t->tiles[1700] = '\0';

    // place initial seed for a mountain along the edge of the map   
    if (seed & 1) {
        y = (seed & 2) ? 1 : 19;
        x = ((seed >> 19) & 0x7F) % 78 + 1;
    }
    else {
        x = (seed & 2) ? 1 : 78;
        y = ((seed >> 19) & 0x7F) % 19 + 1;
    }
    t->tiles[y * 81 + x] = '%';
    queue_vec2_push(&q, x, y);

    // place initial seed for a forest near the center of the map
    x = ((seed >> 17) & 0x3F) % 39 + 39;
    y = ((seed >> 29) & 0x7F) % 15 + 5;
    t->tiles[y * 81 + x] = '^';
    queue_vec2_push(&q, x, y);

    // place initial seeds for required regions, and do this after
    // additional regions so they overwrite in case of collision
    x = (seed & 0x7F) % 78 + 1;
    y = ((seed >> 7) & 0x7F) % 19 + 1;
    t->tiles[y * 81 + x] = '.';
    queue_vec2_push(&q, x, y);
    x = ((seed >> 14) & 0x7F) % 78 + 1;
    y = ((seed >> 21) & 0x7F) % 19 + 1;
    t->tiles[y * 81 + x] = ':';
    queue_vec2_push(&q, x, y);
    x = ((seed >> 28) & 0x7F) % 78 + 1;
    y = ((seed >> 35) & 0x7F) % 19 + 1;
    t->tiles[y * 81 + x] = '~';
    queue_vec2_push(&q, x, y);
    x = ((seed >> 42) & 0x7F) % 78 + 1;
    y = ((seed >> 49) & 0x7F) % 19 + 1;
    t->tiles[y * 81 + x] = ':';
    queue_vec2_push(&q, x, y);
    x = ((seed >> 56) & 0x7F) % 78 + 1;
    y = ((seed >> 31) & 0x7F) % 19 + 1;
    t->tiles[y * 81 + x] = '.';
    queue_vec2_push(&q, x, y);

    // fill out the board
    while (!queue_vec2_pop(&q, &x, &y)) {
        tmp = y * 81 + x;
        if (t->tiles[tmp] == '\2') {
            t->tiles[tmp] = collapse_terrain_tile(t->tiles[tmp - 82],
                t->tiles[tmp - 81], t->tiles[tmp - 80], t->tiles[tmp + 80],
                t->tiles[tmp + 81], t->tiles[tmp + 82], t->tiles[tmp - 1],
                t->tiles[tmp + 1]);
        }

        if (x < 78 && t->tiles[tmp + 1] == ' ') {
            t->tiles[tmp + 1] = '\2';
            queue_vec2_push(&q, x + 1, y);
        }
        if (x > 1 && t->tiles[tmp - 1] == ' ') {
            t->tiles[tmp - 1] = '\2';
            queue_vec2_push(&q, x - 1, y);
        }
        if (y < 19 && t->tiles[tmp + 81] == ' ') {
            t->tiles[tmp + 81] = '\2';
            queue_vec2_push(&q, x, y + 1);
        }
        if (y > 1 && t->tiles[tmp - 81] == ' ') {
            t->tiles[tmp - 81] = '\2';
            queue_vec2_push(&q, x, y - 1);
        }
    }

    // fill in proper borders as '%'
    for (x = 0; x < 80; x++) {
        t->tiles[x] = '%';
        t->tiles[1620 + x] = '%';
    }
    for (y = 0; y < 21; y++) {
        tmp = y * 81;
        t->tiles[tmp] = '%';
        t->tiles[tmp + 79] = '%';
    }

    queue_vec2_free(&q);

    // -------------- //
    // Generate Paths //
    // -------------- //

    n = ((seed >> 5) & 0x7F) % 78 + 1;
    s = ((seed >> 25) & 0x7F) % 78 + 1;
    e = ((seed >> 9) & 0x7F) % 19 + 1;
    w = ((seed >> 29) & 0x7F) % 19 + 1;

    y = (((seed << 2) ^seed) & 0x7F) % 9 + 6;
    x = (((seed << 3) ^ seed) & 0x7F) % 66 + 7;

    for (i = 0; i < 21; i++) {
        if (i < y) {
            t->tiles[i * 81 + n] = '#';
        }
        else {
            t->tiles[i * 81 + s] = '#';
        }
    }
    for (i = 0; i < 80; i++) {
        if (i < x) {
            t->tiles[w * 81 + i] = '#';
        }
        else {
            t->tiles[e * 81 + i] = '#';
        }
    }

    if (n < s) {
        i = n;
        n = s;
        s = i;
    }
    for (i = s; i <= n; i++) {
        t->tiles[y * 81 + i] = '#';
    }
    
    if (w < e) {
        i = w;
        w = e;
        e = i;
    }
    for (i = e; i <= w; i++) {
        t->tiles[i * 81 + x] = '#';
    }

    // ------------------ //
    // Generate Buildings //
    // ------------------ //

    // the number of tiles in the 'path fills'
    // note that this does double count any overlapped tile,
    // and I chose to do this intentionally
    tmp = (n - s) + (w - e) + 2;

    // pick a random tile index from the count
    tmp = ((seed >> 42) ^ (seed)) % tmp;

    for (i = s; i <= n; i++) {
        if (tmp-- == 0) {
            tmp = -(y * 81 + i);
            break;
        }
    }
    // we did not find our chosen tile the first time
    if (tmp >= 0) {
        for (i = e; i <= w; i++) {
            if (tmp-- == 0) {
                tmp = -(i * 81 + x);
                break;
            }
        }
    }
    
    // draw a circular clearing around the chosen tile, making
    // sure to not overwrite paths. this will become our 'town.'
    // at the same time, pick two tiles, one to become the center
    // and the other to be the market.
    count = 0;
    e = (-tmp) % 81;
    n = (-tmp) / 81;
    seed >>= 19; // seed is no longer needed, so we can just overwrite and use it directly
    for (x = e - 3; x < e + 4; x++) {
        for (y = n - 3; y < n + 4; y++) {
            if (x < 1 || x > 78 || y < 1 || y > 19 || t->tiles[y * 81 + x] == '#') {
                continue;
            }

            w = x - e;
            s = y - n;
            if (w * w + s * s <= 9) {
                count++;
                t->tiles[y * 81 + x] = '.';

                if (seed % count == 0) {
                    i = y * 81 + x;
                }
                else if (count > 1 && (seed % (count-1)) == 0) {
                    j = y * 81 + x;
                    if (j == i) {
                        j = i;
                    }
                }
            }
        }
    }

    // it is stated in the project description that the center
    // and market must be "... [r]epresented by one or more 'C'
    // and 'M', respectively" and therefore using just a single
    // tile for each is valid.
    t->tiles[i] = 'C';
    t->tiles[j] = 'M';

    return 0;
}

// prints the terrain to the console. the terrain tiles
// are currently maintained as a string, and printed directly.
// this will likely be adjusted in future assignments.
//
// Parameters:
//  - terrain *t:   a pointer to the terrain struct to print.
//
// Returns:
//  - int:  success flag.
int print_terrain(terrain *t) {
    // will need to be modified in the future, but at this point
    // this is sufficient.
    printf("%s\n", t->tiles);
    return 0;
}