#ifndef _TERRAINMAP_H
#define _TERRAINMAP_H

#include <cstdint>
#include <ncurses.h>

#include "enums.h"

class TerrainMap {
public:
    TerrainMap(const std::uint64_t seed, const std::uint64_t &world_seed, const std::int16_t &world_x, const std::int16_t &world_y);
    ~TerrainMap();

    const std::uint8_t &is_initialized() const { return initialized; }
    
    const TileType &get_tile_at(const std::int16_t& pos) const;

    const std::int16_t &get_north_gate() const;
    const std::int16_t &get_east_gate() const;
    const std::int16_t &get_south_gate() const;
    const std::int16_t &get_west_gate() const;
    const std::int16_t &get_town_center() const;
    const std::int16_t &get_world_x() const;
    const std::int16_t &get_world_y() const;


    void get_as_drawable(chtype t[21][80], ColorPairID c[21][80]) const;

private:
    TileType tiles[1680];
    std::uint8_t initialized = 0;
    std::int16_t world_x, world_y;
    std::int16_t gate_n, gate_e, gate_s, gate_w, town_center;
    std::uint64_t seed;

    void generate_path_random_walk(std::int8_t x, std::int8_t y, const std::int8_t &gx, const std::int8_t &gy, std::uint64_t seed);
    void generate_town(const std::int8_t &ox, const std::int8_t &oy, std::uint64_t seed, const bool &c, const bool &m);
};

#endif