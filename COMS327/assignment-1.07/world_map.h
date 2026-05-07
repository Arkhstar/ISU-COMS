#ifndef _WORLDMAP_H
#define _WORLDMAP_H

#include "trainers.h"

class WorldMap {
public:
    WorldMap();
    ~WorldMap();

    const std::int8_t get_board(const std::int16_t &x, const std::int16_t &y, TerrainMap **out_terrain, TrainerMap **out_trainers);
    void set_num_trainers_origin(const std::int16_t& ntrainers);

    void recalculate_cost_maps();

    const std::int16_t * const get_cost_map(const bool &hiker);

    void set_position(const std::int16_t x, const std::int16_t y);
    const std::int16_t &get_x() const;
    const std::int16_t &get_y() const;
    const Trainer *get_pc() const;

private:
    TerrainMap *boards[401][401];
    TrainerMap *trainers[401][401];

    std::int16_t x, y, num_trainers_origin;

    Trainer *active_player;

    std::uint64_t seed;

    std::int16_t cost_map[2][1680];
};

#endif