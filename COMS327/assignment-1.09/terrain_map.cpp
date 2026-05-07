#include "terrain_map.h"

#include <cmath>

#include "map_macros.h"
#include "queue.h"
#include <string>
#include <iostream>

void count_neighbors(
const TileType &t,
std::int8_t *g, std::int8_t *p, std::int8_t *f,
std::int8_t *w, std::int8_t *m, std::int8_t *e) {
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

const TileType collapse_tile(
const TileType ul, const TileType uu, const TileType ur,
const TileType dl, const TileType dd, const TileType dr,
const TileType ll, const TileType rr) {
    std::int8_t grass, plains, forests, water, mountains, empty;
    grass = plains = forests = water = mountains = empty = 0;
    count_neighbors(uu, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors(dd, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors(ll, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors(rr, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors(ul, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors(ur, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors(dl, &grass, &plains, &forests, &water, &mountains, &empty);
    count_neighbors(dr, &grass, &plains, &forests, &water, &mountains, &empty);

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

void TerrainMap::generate_path_random_walk(
std::int8_t x, std::int8_t y,
const std::int8_t &gx, const std::int8_t &gy, std::uint64_t seed) {
    std::uint64_t f;
    while (x != gx || y != gy) {
        this->tiles[VEC2IDX(x, y)] = TILE_TYPE_PATH;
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
    this->tiles[VEC2IDX(gx, gy)] = TILE_TYPE_PATH;
}

void TerrainMap::generate_town(const std::int8_t &ox, const std::int8_t &oy, std::uint64_t seed, const bool &c, const bool &m) {
    std::int8_t x, y;
    std::int16_t count, i, j;
    count = 0;
    i = j = -1;
    for (x = ox - 3; x < ox + 4; x++) {
        for (y = oy - 3; y < oy + 4; y++) {
            if (x < 1 || x > 78 || y < 1 || y > 19 || this->tiles[VEC2IDX(x, y)] == TILE_TYPE_PATH) {
                continue;
            }
            if ((x - ox) * (x - ox) + (y - oy) * (y - oy) <= 9) {
                this->tiles[VEC2IDX(x, y)] = TILE_TYPE_PLAINS;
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
        this->tiles[i] = TILE_TYPE_CENTER;
    }
    if (m && j >= 0) {
        this->tiles[j] = TILE_TYPE_MARKET;
    }
}

TerrainMap::TerrainMap(
const std::uint64_t seed, const std::uint64_t &world_seed,
const std::int16_t &world_x, const std::int16_t &world_y) {
    std::int8_t x, y, n, e, s, w;
    std::int16_t tmp;

    Queue q;

    this->world_x = world_x;
    this->world_y = world_y;
    this->seed = seed;

    for (x = 0; x < 80; x++) {
        this->tiles[x] = TILE_TYPE_BORDER;
        this->tiles[VEC2IDX(x, 20)] = TILE_TYPE_BORDER;
    }
    for (y = 0; y < 21; y++) {
        tmp = y * 80;
        this->tiles[tmp] = TILE_TYPE_BORDER;
        this->tiles[tmp + 79] = TILE_TYPE_BORDER;
    }
    for (y = 1; y < 20; y++) {
        for (x = 1; x < 79; x++) {
            this->tiles[VEC2IDX(x, y)] = TILE_TYPE_UNSET_NULL;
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
    this->tiles[VEC2IDX(x, y)] = TILE_TYPE_MOUNTAIN;
    if (!q.push(x, y)) {
        return;
    }
    x = ((seed >> 17) & 0x3F) % 39 + 39;
    y = ((seed >> 29) & 0x7F) % 15 + 5;
    this->tiles[VEC2IDX(x, y)] = TILE_TYPE_FOREST;
    if (!q.push(x, y)) {
        return;
    }
    x = (seed & 0x7F) % 78 + 1;
    y = ((seed >> 7) & 0x7F) % 19 + 1;
    this->tiles[VEC2IDX(x, y)] = TILE_TYPE_PLAINS;
    if (!q.push(x, y)) {
        return;
    }
    x = ((seed >> 14) & 0x7F) % 78 + 1;
    y = ((seed >> 21) & 0x7F) % 19 + 1;
    this->tiles[VEC2IDX(x, y)] = TILE_TYPE_GRASS;
    if (!q.push(x, y)) {
        return;
    }
    x = ((seed >> 28) & 0x7F) % 78 + 1;
    y = ((seed >> 35) & 0x7F) % 19 + 1;
    this->tiles[VEC2IDX(x, y)] = TILE_TYPE_WATER;
    if (!q.push(x, y)) {
        return;
    }
    x = ((seed >> 42) & 0x7F) % 78 + 1;
    y = ((seed >> 49) & 0x7F) % 19 + 1;
    this->tiles[VEC2IDX(x, y)] = TILE_TYPE_GRASS;
    if (!q.push(x, y)) {
        return;
    }
    x = ((seed >> 56) & 0x7F) % 78 + 1;
    y = ((seed >> 31) & 0x7F) % 19 + 1;
    this->tiles[VEC2IDX(x, y)] = TILE_TYPE_PLAINS;
    if (!q.push(x, y)) {
        return;
    }

    int _qpop_timeout = 0;
    while (q.pop(x, y) && (_qpop_timeout++ < 999999999)) {
        tmp = VEC2IDX(x, y);
        if (this->tiles[tmp] == TILE_TYPE_UNSET_ENQUEUED) {
            this->tiles[tmp] = collapse_tile(this->tiles[tmp - 81],
                this->tiles[tmp - 80], this->tiles[tmp - 79], this->tiles[tmp + 79],
                this->tiles[tmp + 80], this->tiles[tmp + 81], this->tiles[tmp - 1],
                this->tiles[tmp + 1]);
        }
        if (x < 79 && this->tiles[tmp + 1] == TILE_TYPE_UNSET_NULL) {
            this->tiles[tmp + 1] = TILE_TYPE_UNSET_ENQUEUED;
            if (!q.push(x + 1, y)) {
                return;
            }
        }
        if (x > 1 && this->tiles[tmp - 1] == TILE_TYPE_UNSET_NULL) {
            this->tiles[tmp - 1] = TILE_TYPE_UNSET_ENQUEUED;
            if (!q.push(x - 1, y)) {
                return;
            }
        }
        if (y < 19 && this->tiles[tmp + 80] == TILE_TYPE_UNSET_NULL) {
            this->tiles[tmp + 80] = TILE_TYPE_UNSET_ENQUEUED;
            if (!q.push(x, y + 1)) {
                return;
            }
        }
        if (y > 1 && this->tiles[tmp - 80] == TILE_TYPE_UNSET_NULL) {
            this->tiles[tmp - 80] = TILE_TYPE_UNSET_ENQUEUED;
            if (!q.push(x, y - 1)) {
                return;
            }
        }
    }

    n = ((world_seed ^ ((std::uint64_t)(world_x) << 16 | (std::uint64_t)(world_y - 1)))) % 78 + 1;
    s = ((world_seed ^ ((std::uint64_t)(world_x) << 16 | (std::uint64_t)(world_y)))) % 78 + 1;
    e = ((world_seed ^ ((std::uint64_t)(world_x + 1) << 16 | (std::uint64_t)(world_y)))) % 19 + 1;
    w = ((world_seed ^ ((std::uint64_t)(world_x) << 16 | (std::uint64_t)(world_y)))) % 19 + 1;
    y = (((seed << 2) ^ seed) & 0x7F) % 9 + 6;
    x = (((seed << 3) ^ seed) & 0x7F) % 66 + 7;

    if (world_x > 0) {
        this->generate_path_random_walk(1, w, x, y, seed);
        this->gate_w = w * 80;
        this->tiles[this->gate_w] = TILE_TYPE_GATE;
    }
    else {
        this->gate_w = -1;
    }
    if (world_x < 400) {
        this->generate_path_random_walk(78, e, x, y, seed);
        this->gate_e = e * 80 + 79;
        this->tiles[this->gate_e] = TILE_TYPE_GATE;
    }
    else {
        this->gate_e = -1;
    }
    if (world_y > 0) {
        this->generate_path_random_walk(n, 1, x, y, seed);
        this->gate_n = n;
        this->tiles[this->gate_n] = TILE_TYPE_GATE;
    }
    else {
        this->gate_n = -1;
    }
    if (world_y < 400) {
        this->generate_path_random_walk(s, 19, x, y, seed);
        this->gate_s = 1600 + s;
        this->tiles[this->gate_s] = TILE_TYPE_GATE;
    }
    else {
        this->gate_s = -1;
    }

    this->town_center = VEC2IDX(x, y);
    if (world_x == world_y && world_x == 200) {
        this->generate_town(x, y, seed >> 19, true, true);
    }
    else if (((seed >> 13) ^ seed) % 100 > (std::uint64_t)(tmp = 50 - 45 * (std::abs(world_x - 200) + std::abs(world_y - 200)) / 200)) {
        if (((seed >> 27) ^ seed) % 100 > (std::uint64_t)tmp) {
            this->generate_town(x, y, seed >> 19, true, true);
        }
        else {
            this->generate_town(x, y, seed >> 19, (seed & 128) == 0, (seed & 128) != 0);
        }
    }

    this->initialized = 1;
}

TerrainMap::~TerrainMap() {}

const TileType &TerrainMap::get_tile_at(const std::int16_t& pos) const {
    return this->tiles[pos];
}

const std::int16_t &TerrainMap::get_north_gate() const {
    return this->gate_n;
}
const std::int16_t &TerrainMap::get_east_gate() const {
    return this->gate_e;
}
const std::int16_t &TerrainMap::get_south_gate() const {
    return this->gate_s;
}
const std::int16_t &TerrainMap::get_west_gate() const {
    return this->gate_w;
}
const std::int16_t &TerrainMap::get_town_center() const {
    return this->town_center;
}

const std::int16_t &TerrainMap::get_world_x() const {
    return this->world_x;
}
const std::int16_t &TerrainMap::get_world_y() const {
    return this->world_y;
}

static const char TILE_CHARACTERS[10] = { '%', '.', ':', '^', '~', '%', '#', '#', 'C', 'M' };
static const ColorPairID TILE_COLORS[10] = { COLOR_PAIR_ID_DARK_ORANGE, COLOR_PAIR_ID_LIGHT_GREEN, COLOR_PAIR_ID_DARK_GREEN, COLOR_PAIR_ID_DARK_GREEN, COLOR_PAIR_ID_BLUE, COLOR_PAIR_ID_LIGHT_ORANGE, COLOR_PAIR_ID_YELLOW, COLOR_PAIR_ID_YELLOW, COLOR_PAIR_ID_DARK_RED, COLOR_PAIR_ID_DARK_VIOLET };
void TerrainMap::get_as_drawable(chtype t[21][80], ColorPairID c[21][80]) const {
    std::int8_t x, y;
    std::int16_t tmp;

    for (y = 0; y < 21; y++) {
        tmp = VEC2IDX(0, y);
        for (x = 0; x < 80; x++) {
            if (this->tiles[tmp] < 0) {
                t[y][x] = '+';
                c[y][x] = COLOR_PAIR_ID_WHITE;
            }
            else {
                t[y][x] = TILE_CHARACTERS[this->tiles[tmp]];
                c[y][x] = TILE_COLORS[this->tiles[tmp]];
            }
            tmp += 1;
        }
    }
}