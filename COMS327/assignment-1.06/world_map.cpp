#include "world_map.h"

#include <cstdlib>

#define GET_RANDOM_SEED (((std::uint64_t)rand() << 48) ^ ((std::uint64_t)rand() << 32) ^ ((std::uint64_t)rand() << 16) ^ ((std::uint64_t)rand()))

WorldMap::WorldMap() {
    std::int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            this->boards[x][y] = nullptr;
            this->trainers[x][y] = nullptr;
        }
    }
    this->x = 200;
    this->y = 200;
    this->num_trainers_origin = 10;
    this->seed = GET_RANDOM_SEED;
}

WorldMap::~WorldMap() {
    std::int16_t x, y;
    for (x = 0; x < 401; x++) {
        for (y = 0; y < 401; y++) {
            if (this->boards[x][y]) {
                delete this->boards[x][y];
            }
            if (this->trainers[x][y]) {
                delete this->trainers[x][y];
            }
        }
    }
}

void WorldMap::set_num_trainers_origin(const std::int16_t& ntrainers) {
    if (ntrainers > 1481) {
        this->num_trainers_origin = 1481;
    }
    else {
        this->num_trainers_origin = ntrainers;
    }
}

const std::int8_t WorldMap::get_board(const std::int16_t &x, const std::int16_t &y, TerrainMap **out_terrain, TrainerMap **out_trainers) {
    if (x < 0 || x >= 401 || y < 0 || y >= 401) {
        return 1;
    }
    std::int8_t pc_x = -1, pc_y = -1;
    if (!this->boards[x][y]) {
        this->boards[x][y] = new TerrainMap(GET_RANDOM_SEED, this->seed, x, y);
        if (!this->boards[x][y] || !this->boards[x][y]->is_initialized()) {
            return 2;
        }
    }
    if (!this->trainers[x][y]) {
        this->trainers[x][y] = new TrainerMap(*this->boards[x][y], this->num_trainers_origin, GET_RANDOM_SEED, pc_x, pc_y);
        if (!this->trainers[x][y] || !this->trainers[x][y]->is_initialized()) {
            return 3;
        }
    }
    if (out_terrain) {
        *out_terrain = this->boards[x][y];
    }
    if (out_trainers) {
        *out_trainers = this->trainers[x][y];
    }
    this->active_player = this->trainers[x][y]->get_trainer_by_id(0);
    return 0;
}

void WorldMap::recalculate_cost_maps() {
    TerrainMap *terrain;
    TrainerMap *trainers;
    if (!this->get_board(this->x, this->y, &terrain, &trainers)) {
        trainers->recalculate_cost_maps(*terrain, active_player->get_position_x(), active_player->get_position_y(), this->cost_map[0], this->cost_map[1]);
    }
}

const std::int16_t * const WorldMap::get_cost_map(const bool &hiker) {
    if (hiker) {
        return this->cost_map[0];
    }
    return this->cost_map[1];
}

void WorldMap::set_position(const std::int16_t x, const std::int16_t y) {
    this->x = x;
    this->y = y;
}

const std::int16_t &WorldMap::get_x() const {
    return this->x;
}

const std::int16_t &WorldMap::get_y() const {
    return this->y;
}

const Trainer *WorldMap::get_pc() const {
    return this->active_player;
}