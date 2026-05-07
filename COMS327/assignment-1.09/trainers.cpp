#include "trainers.h"

#include <cstddef>
#include <cstdlib>

#include "map_macros.h"

std::int8_t get_offset_from_direction(const std::int8_t &d) {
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

Trainer::Trainer(
const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial,
const TravelType &travel, TerrainMap &terrain, TrainerMap &map,
const char map_character, const char *list_title, const char *defeated_message) :
SYMBOL(map_character), TITLE(list_title), DEFEATED_MESSAGE(defeated_message), ENCOUNTER_TITLE("Trainer Battle") {
    this->potions = 10;
    this->revives = 10;
    this->pokeballs = 10;
    this->x = bx;
    this->y = by;
    this->idx = serial;
    this->travel_type = travel;
    this->defeated = 0;
    this->d = -1;
    map.add_trainer(this, VEC2IDX(bx, by));
    give_random_pokemon(terrain.get_world_x(), terrain.get_world_y(), false);
}
Trainer::Trainer() :
SYMBOL('+'), TITLE(""), DEFEATED_MESSAGE(""), ENCOUNTER_TITLE("Random Encounter") {
    this->potions = 10;
    this->revives = 10;
    this->pokeballs = 10;
    this->x = -1;
    this->y = -1;
    this->idx = -1;
    this->travel_type = TRAVEL_TYPE_MAX;
    this->defeated = 0;
    this->d = -1;
}
Trainer::~Trainer() {
    std::uint8_t i;
    for (i = 0; i < 6; i++) {
        if (this->pokemon[i] != nullptr) {
            delete this->pokemon[i];
        }
    }
}

const std::int16_t &Trainer::get_serial_id() const {
    return this->idx;
}
const std::int8_t &Trainer::is_defeated() const {
    return this->defeated;
}
const std::int16_t Trainer::get_position() const {
    return VEC2IDX(this->x, this->y);
}
const std::int8_t &Trainer::get_position_x() const {
    return this->x;
}
const std::int8_t &Trainer::get_position_y() const {
    return this->y;
}
const TravelType &Trainer::get_travel_type() const {
    return this->travel_type;
}

void Trainer::set_position(std::int8_t x, std::int8_t y) {
    this->x = x;
    this->y = y;
}

void Trainer::defeat() {
    this->defeated = 1;
}

const bool Trainer::give_pokemon(Pokemon *pokemon) {
    std::uint8_t i;
    for (i = 0; i < 6; i++) {
        if (!this->pokemon[i]) {
            this->pokemon[i] = pokemon;
            return true;
        }
    }
    return false;
}
void Trainer::give_random_pokemon(const std::int16_t &world_x, const std::int16_t &world_y, const bool &force_only_one) {
    std::uint8_t i, k;
    for (i = 0; i < 6; i++) {
        if (this->pokemon[i]) {
            delete this->pokemon[i];
        }
    }
    if (force_only_one) {
        k = 1;
    }
    else {
        k = 6;
    }
    std::int32_t num_pokemon = 0;
    for (CSVDataTypes::Pokemon p : Database::getInstance()->get_data_pokemon()) {
        // the non-default pokemon do not play nicely with how i want things to work...
        // and really they shouldn't be included here anyways...
        if (p.is_default) num_pokemon++;
    }
    for (i = 0; i < k; i++) {
        std::int16_t manhattan_dist = abs(200 - world_x) + abs(200 - world_y);
        std::uint8_t level = 1;
        if (manhattan_dist <= 200) {
            level = rand() % std::max(1, manhattan_dist / 2) + 1;
        }
        else {
            level = std::min(100, rand() % std::max(1, (manhattan_dist - 200) / 2) + (manhattan_dist - 200) / 2 + 1);
        }
        Pokemon *p = new Pokemon(rand() % num_pokemon, level);
        if (!p) {
            throw 1;
        }
        this->pokemon[i] = p;
        if (rand() % 100 >= 60) {
            break;
        }
    }
}
Pokemon **Trainer::get_pokemon() {
    return this->pokemon;
}

WildEncounter::WildEncounter() : Trainer() {}
WildEncounter::~WildEncounter() {}
std::int32_t WildEncounter::ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) { return 0; }

TrainerPlayer::TrainerPlayer(const std::int8_t &bx, const std::int8_t &by, TerrainMap &terrain, TrainerMap &map) : Trainer(bx, by, 0, TRAVEL_TYPE_PC, terrain, map, '@', "", "") {
    std::uint8_t i; // remove any pokemon the player may have erroneously obtained
    for (i = 0; i < 6; i++) {
        if (this->pokemon[i] != nullptr) {
            delete this->pokemon[i];
            this->pokemon[i] = nullptr;
        }
    }
}
TrainerPlayer::~TrainerPlayer() {}
std::int32_t TrainerPlayer::ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) { return 0; }

TrainerHiker::TrainerHiker(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map) : Trainer(bx, by, serial, TRAVEL_TYPE_HIKER, terrain, map, 'h', "   Hiker", "This Hiker has already been defeated! Nice job!") {}
TrainerHiker::~TrainerHiker() {}
std::int32_t TrainerHiker::ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) {
    if (this->is_defeated()) {
        return 127;
    }
    std::int16_t best_cost, pos, move_to;
    best_cost = infty;
    pos = this->get_position();
    move_to = -1;
    if (costs[pos - 81] < best_cost && (!trainers.get_trainer_at(pos - 81) || trainers.get_trainer_at(pos - 81)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos - 81;
        best_cost = costs[move_to];
    }
    if (costs[pos - 80] < best_cost && (!trainers.get_trainer_at(pos - 80) || trainers.get_trainer_at(pos - 80)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos - 80;
        best_cost = costs[move_to];
    }
    if (costs[pos - 79] < best_cost && (!trainers.get_trainer_at(pos - 79) || trainers.get_trainer_at(pos - 79)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos - 79;
        best_cost = costs[move_to];
    }
    if (costs[pos + 79] < best_cost && (!trainers.get_trainer_at(pos + 79) || trainers.get_trainer_at(pos + 79)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos + 79;
        best_cost = costs[move_to];
    }
    if (costs[pos + 80] < best_cost && (!trainers.get_trainer_at(pos + 80) || trainers.get_trainer_at(pos + 80)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos + 80;
        best_cost = costs[move_to];
    }
    if (costs[pos + 81] < best_cost && (!trainers.get_trainer_at(pos + 81) || trainers.get_trainer_at(pos + 81)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos + 81;
        best_cost = costs[move_to];
    }
    if (costs[pos - 1] < best_cost && (!trainers.get_trainer_at(pos - 1) || trainers.get_trainer_at(pos - 1)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos - 1;
        best_cost = costs[move_to];
    }
    if (costs[pos + 1] < best_cost && (!trainers.get_trainer_at(pos + 1) || trainers.get_trainer_at(pos + 1)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos + 1;
        best_cost = costs[move_to];
    }
    if (move_to == -1) {
        return 127;
    }
    if (!trainers.get_trainer_at(move_to)) {
        trainers.move_trainer(pos, move_to);
        return best_cost;
    }
    else if (trainers.get_trainer_at(move_to)->get_type() == TRAINER_TYPE_PLAYER) {
        return -1;
    }
    return 127;
}

TrainerRival::TrainerRival(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map) : Trainer(bx, by, serial, TRAVEL_TYPE_LAND, terrain, map, 'r', "   Rival", "This Rival has already been defeated! Nice job!") {}
TrainerRival::~TrainerRival() {}
std::int32_t TrainerRival::ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) {
    if (this->is_defeated()) {
        return 127;
    }
    std::int16_t best_cost, pos, move_to;
    best_cost = infty;
    pos = this->get_position();
    move_to = -1;
    if (costs[pos - 81] < best_cost && (!trainers.get_trainer_at(pos - 81) || trainers.get_trainer_at(pos - 81)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos - 81;
        best_cost = costs[move_to];
    }
    if (costs[pos - 80] < best_cost && (!trainers.get_trainer_at(pos - 80) || trainers.get_trainer_at(pos - 80)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos - 80;
        best_cost = costs[move_to];
    }
    if (costs[pos - 79] < best_cost && (!trainers.get_trainer_at(pos - 79) || trainers.get_trainer_at(pos - 79)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos - 79;
        best_cost = costs[move_to];
    }
    if (costs[pos + 79] < best_cost && (!trainers.get_trainer_at(pos + 79) || trainers.get_trainer_at(pos + 79)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos + 79;
        best_cost = costs[move_to];
    }
    if (costs[pos + 80] < best_cost && (!trainers.get_trainer_at(pos + 80) || trainers.get_trainer_at(pos + 80)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos + 80;
        best_cost = costs[move_to];
    }
    if (costs[pos + 81] < best_cost && (!trainers.get_trainer_at(pos + 81) || trainers.get_trainer_at(pos + 81)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos + 81;
        best_cost = costs[move_to];
    }
    if (costs[pos - 1] < best_cost && (!trainers.get_trainer_at(pos - 1) || trainers.get_trainer_at(pos - 1)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos - 1;
        best_cost = costs[move_to];
    }
    if (costs[pos + 1] < best_cost && (!trainers.get_trainer_at(pos + 1) || trainers.get_trainer_at(pos + 1)->get_type() == TRAINER_TYPE_PLAYER)) {
        move_to = pos + 1;
        best_cost = costs[move_to];
    }
    if (!trainers.get_trainer_at(move_to)) {
        trainers.move_trainer(pos, move_to);
        return best_cost;
    }
    if (move_to == -1) {
        return 127;
    }
    else if (trainers.get_trainer_at(move_to)->get_type() == TRAINER_TYPE_PLAYER) {
        return -1;
    }
    return 127;
}

TrainerPacer::TrainerPacer(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, const bool &swimmer, TerrainMap &terrain, TrainerMap &map) : Trainer(bx, by, serial, swimmer ? TRAVEL_TYPE_WATER : TRAVEL_TYPE_LAND, terrain, map, 'p', "   Pacer", "This Pacer has already been defeated! Nice job!") {}
TrainerPacer::~TrainerPacer() {}
std::int32_t TrainerPacer::ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) {
    std::int16_t pos, move_to;
    if (this->d < 0) {
        this->d = rand() % 8;
    }
    pos = this->get_position();
    move_to = pos + get_offset_from_direction(this->d);
    if (trainers.get_tile_cost(this->travel_type, terrain.get_tile_at(move_to)) >= infty || (trainers.get_trainer_at(move_to) && trainers.get_trainer_at(move_to)->get_type() != TRAINER_TYPE_PLAYER)) {
        this->d = (this->d + 4) % 8;
        move_to = pos + get_offset_from_direction(this->d);
    }
    if (trainers.get_tile_cost(this->travel_type, terrain.get_tile_at(move_to)) >= infty) {
        this->d = rand() % 8;
        return 10;
    }
    if (!trainers.get_trainer_at(move_to)) {
        trainers.move_trainer(pos, move_to);
        return trainers.get_tile_cost(this->travel_type, terrain.get_tile_at(move_to));
    }
    else if (trainers.get_trainer_at(move_to)->get_type() == TRAINER_TYPE_PLAYER && !this->is_defeated()) {
        return -1;
    }
    return 10;
}

TrainerWanderer::TrainerWanderer(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, const bool &swimmer, TerrainMap &terrain, TrainerMap &map) : Trainer(bx, by, serial, swimmer ? TRAVEL_TYPE_WATER : TRAVEL_TYPE_LAND, terrain, map, 'w', "Wanderer", "This Wanderer has already been defeated! Nice job!") {}
TrainerWanderer::~TrainerWanderer() {}
std::int32_t TrainerWanderer::ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) {
    std::int16_t pos, move_to;
    if (this->d < 0) {
        this->d = rand() % 8;
    }
    pos = this->get_position();
    move_to = pos + get_offset_from_direction(this->d);
    if (trainers.get_tile_cost(this->travel_type, terrain.get_tile_at(move_to)) >= infty || terrain.get_tile_at(pos) != terrain.get_tile_at(move_to) || (trainers.get_trainer_at(move_to) && trainers.get_trainer_at(move_to)->get_type() != TRAINER_TYPE_PLAYER)) {
        this->d = (this->d + 4) % 8;
        return 10;
    }
    if (!trainers.get_trainer_at(move_to)) {
        trainers.move_trainer(pos, move_to);
        return trainers.get_tile_cost(this->travel_type, terrain.get_tile_at(move_to));
    }
    else if (trainers.get_trainer_at(move_to)->get_type() == TRAINER_TYPE_PLAYER && !this->is_defeated()) {
        return -1;
    }
    return 10;
}

TrainerSentry::TrainerSentry(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map) : Trainer(bx, by, serial, TRAVEL_TYPE_LAND, terrain, map, 's', "  Sentry", "This Sentry has already been defeated! Nice job!") {}
TrainerSentry::~TrainerSentry() {}
std::int32_t TrainerSentry::ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) { return 127; }

TrainerExplorer::TrainerExplorer(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map) : Trainer(bx, by, serial, TRAVEL_TYPE_LAND, terrain, map, 'e', "Explorer", "This Explorer has already been defeated! Nice job!") {}
TrainerExplorer::~TrainerExplorer() {}
std::int32_t TrainerExplorer::ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) {
    std::int16_t pos, move_to;
    if (this->d < 0) {
        this->d = rand() % 8;
    }
    pos = this->get_position();
    move_to = pos + get_offset_from_direction(this->d);
    if (trainers.get_tile_cost(this->travel_type, terrain.get_tile_at(move_to)) >= infty || (trainers.get_trainer_at(move_to) && trainers.get_trainer_at(move_to)->get_type() != TRAINER_TYPE_PLAYER)) {
        this->d = rand() % 8;
        return 10;
    }
    if (!trainers.get_trainer_at(move_to)) {
        trainers.move_trainer(pos, move_to);
        return trainers.get_tile_cost(this->travel_type, terrain.get_tile_at(move_to));
    }
    else if (trainers.get_trainer_at(move_to)->get_type() == TRAINER_TYPE_PLAYER && !this->is_defeated()) {
        return -1;
    }
    return 10;
}

#define RANDOMIZE_SEED { \
    seed ^= seed << 13; \
    seed ^= seed >> 7; \
    seed ^= seed << 16; \
}
Trainer *new_random_trainer(const std::int8_t &x, const std::int8_t &y, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map, const TileType &tile, const std::uint64_t &seed) {
    if (tile == TILE_TYPE_FOREST || tile == TILE_TYPE_MOUNTAIN) {
        return new TrainerHiker(x, y, serial, terrain, map);
    }
    if (tile == TILE_TYPE_WATER) {
        if (seed & 1) {
            return new TrainerPacer(x, y, serial, true, terrain, map);
        }
        else {
            return new TrainerWanderer(x, y, serial, true, terrain, map);
        }
    }
    if (tile == TILE_TYPE_CENTER || tile == TILE_TYPE_MARKET) {
        return new TrainerExplorer(x, y, serial, terrain, map);
    }
    switch ((seed >> 13) % 6) {
    case 0:
        return new TrainerHiker(x, y, serial, terrain, map);
    case 1:
        return new TrainerRival(x, y, serial, terrain, map);
    case 2:
        return new TrainerPacer(x, y, serial, false, terrain, map);
    case 3:
        return new TrainerWanderer(x, y, serial, false, terrain, map);
    case 4:
        return new TrainerSentry(x, y, serial, terrain, map);
    case 5:
        return new TrainerExplorer(x, y, serial, terrain, map);
    }
    return nullptr;
}
TrainerMap::TrainerMap(
TerrainMap &terrain, const std::int16_t &ntrainers, std::uint64_t seed,
const std::int8_t pc_x, const std::int8_t pc_y) {
    std::int8_t x, y;
    std::int16_t tmp;

    this->num_trainers = ntrainers;
    this->seed = seed;

    if (!(this->nodes = new TurnOrderNode[ntrainers + 1])) {
        return;
    }

    heap_init(&(this->turn_order), &TurnOrderNode::compare, NULL);

    for (tmp = 0; tmp < 1680; tmp++) {
        this->trainers[tmp] = nullptr;
    }

    if (!(this->nodes[0].trainer = new TrainerPlayer(
        (pc_x > 0 && pc_x < 79 ? pc_x : (terrain.get_town_center() % 80)),
        (pc_y > 0 && pc_y < 19 ? pc_y : (terrain.get_town_center() / 80)),
        terrain,
        *this
    ))) {
        return;
    }
    this->nodes[0].hn = heap_insert(&(this->turn_order), &(this->nodes[0]));
    RANDOMIZE_SEED
    if (ntrainers > 0) {
        if (ntrainers > 1) {
            this->get_random_position(terrain, seed, false, x, y, NULL);
            if (!(this->nodes[1].trainer = new TrainerHiker(x, y, 1, terrain, *this))) {
                return;
            }
            this->nodes[1].hn = heap_insert(&(this->turn_order), &(this->nodes[1]));
            RANDOMIZE_SEED
            this->get_random_position(terrain, seed, false, x, y, NULL);
            if (!(this->nodes[2].trainer = new TrainerRival(x, y, 2, terrain, *this))) {
                return;
            }
            this->nodes[2].hn = heap_insert(&(this->turn_order), &(this->nodes[2]));
            RANDOMIZE_SEED
            TileType requested_tile_type;
            for (tmp = 3; tmp <= ntrainers; tmp++) {
                this->get_random_position(terrain, seed, true, x, y, &requested_tile_type);
                if (!(this->nodes[tmp].trainer = new_random_trainer(x, y, tmp, terrain, *this, requested_tile_type, seed))) {
                    return;
                }
                this->nodes[tmp].hn = heap_insert(&(this->turn_order), &(this->nodes[tmp]));
                RANDOMIZE_SEED
            }
        }
        else {
            this->get_random_position(terrain, seed, false, x, y, NULL);
            if (seed & 23) {
                if (!(this->nodes[1].trainer = new TrainerHiker(x, y, 1, terrain, *this))) {
                    return;
                }
            }
            else {
                if (!(this->nodes[1].trainer = new TrainerRival(x, y, 1, terrain, *this))) {
                    return;
                }
            }
            this->nodes[1].hn = heap_insert(&(this->turn_order), &(this->nodes[1]));
        }
    }

    this->initialized = 1;
}

TrainerMap::~TrainerMap() {
    std::int16_t i;
    heap_delete(&(this->turn_order));
    if (this->nodes) {
        for (i = 0; i <= this->num_trainers; i++) {
            if (this->nodes[i].trainer) {
                delete this->nodes[i].trainer;
            }
        }
        delete[] this->nodes;
    }
}

const bool TrainerMap::get_random_position(
const TerrainMap &terrain, const std::uint64_t &s, const bool &can_be_water,
std::int8_t &x, std::int8_t &y, TileType *tile) {
    std::int16_t i, tmp;
    std::int8_t tx, ty;

    tx = ((s << 13) ^ s) % 78 + 1;
    ty = ((s >> 7) ^ s) % 19 + 1;
    for (i = 0; i < 1482; i++) {
        tmp = VEC2IDX(tx, ty);
        if (!this->trainers[tmp]) {
            if (terrain.get_tile_at(tmp) != TILE_TYPE_WATER || can_be_water) {
                x = tx;
                y = ty;
                if (tile) {
                    *tile = terrain.get_tile_at(tmp);
                }
                return true;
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
    return false;
}

static const std::int16_t TRAVEL_COST[4][10] = {
    { infty,    10,    20, infty, infty, infty,    10,    10,    10,    10 },
    { infty,    10,    15,    15, infty,    15,    10, infty,    50,    50 },
    { infty,    10,    20, infty, infty, infty,    10, infty,    50,    50 },
    { infty, infty, infty, infty,     7, infty, infty, infty, infty, infty }
};
void TrainerMap::calculate_cost_map(const TerrainMap &terrain, const std::int8_t &pc_x, const std::int8_t &pc_y, const TravelType &traveller, std::int16_t *out) {
    std::int8_t x, nx, y, ny;
    std::int16_t c;
    heap_t h;

    PathfindingNode pnodes[21][80];
    PathfindingNode *current;

    static const std::int8_t DX[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
    static const std::int8_t DY[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };

    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            pnodes[y][x].d = infty;
            pnodes[y][x].x = x;
            pnodes[y][x].y = y;
            pnodes[y][x].hn = NULL;
        }
    }
    heap_init(&h, &PathfindingNode::compare, NULL);

    pnodes[pc_y][pc_x].d = 0;
    pnodes[pc_y][pc_x].hn = heap_insert(&h, &pnodes[pc_y][pc_x]);

    int _pathfind_timeout = 0;
    while ((current = static_cast<PathfindingNode *>(heap_remove_min(&h))) && (_pathfind_timeout++ < 999999999)) {
        current->hn = NULL;
        if (current->d == infty) {
            continue;
        }
        for (x = 0; x < 8; x++) {
            nx = current->x + DX[x];
            ny = current->y + DY[x];
            if (nx < 0 || nx >= 80 || ny < 0 || ny >= 21) {
                continue;
            }
            c = TRAVEL_COST[traveller][terrain.get_tile_at(VEC2IDX(nx, ny))];
            if (c <= 0 || c >= infty) {
                continue;
            }
            else {
                c += current->d;
            }
            if (c < pnodes[ny][nx].d) {
                pnodes[ny][nx].d = c;
                if (!pnodes[ny][nx].hn) {
                    pnodes[ny][nx].hn = heap_insert(&h, &pnodes[ny][nx]);
                }
                else {
                    heap_decrease_key_no_replace(&h, pnodes[ny][nx].hn);
                }
            }
        }
    }
    heap_delete(&h);
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            *(out + VEC2IDX(x, y)) = pnodes[y][x].d;
        }
    }
}

void TrainerMap::add_trainer(Trainer *trainer, const std::int16_t &position) {
    this->trainers[position] = trainer;
}

Trainer *TrainerMap::get_trainer_at(const std::int16_t &position) const {
    return this->trainers[position];
}

Trainer *TrainerMap::get_trainer_by_id(const std::int16_t &serial) const {
    return this->nodes[serial].trainer;
}

std::int16_t TrainerMap::get_tile_cost(const TravelType& traveller, const TileType &tile) {
    return TRAVEL_COST[traveller][tile];
}

std::int8_t TrainerMap::move_trainer(const std::int16_t &at, const std::int16_t &to) {
    if (!this->trainers[at]) {
        return 1;
    }
    if (this->trainers[to]) {
        return 2;
    }
    Trainer *t;
    t = this->trainers[at];
    this->trainers[to] = t;
    this->trainers[at] = nullptr;
    t->set_position(to % 80, to / 80);
    return 0;
}

void TrainerMap::swap_trainers(const std::int16_t &at, const std::int16_t &to) {
    Trainer *t;
    t = this->trainers[at];
    this->trainers[at] = this->trainers[to];
    this->trainers[to] = t;
    if (this->trainers[at]) {
        this->trainers[at]->set_position(at % 80, at / 80);
    }
    if (this->trainers[to]) {
        this->trainers[to]->set_position(to % 80, to / 80);
    }
}

std::int16_t get_tile_cost(const TravelType& traveller, const TileType &tile) {
    return TRAVEL_COST[traveller][tile];
}

const std::int16_t &TrainerMap::get_number_of_trainers() const {
    return this->num_trainers;
}

heap_t &TrainerMap::get_turn_queue() {
    return this->turn_order;
}
    
void TrainerMap::get_as_drawable(unsigned int t[21][80], ColorPairID c[21][80]) const {
    std::int16_t i;
    std::int8_t x, y;
    Trainer *trainer = nullptr;
    for (i = 0; i <= this->num_trainers; i++) {
        trainer = this->nodes[i].trainer;
        if (!trainer) { // safety check
            continue;
        }
        x = trainer->get_position_x();
        y = trainer->get_position_y();
        t[y][x] = trainer->SYMBOL;
        c[y][x] = trainer->is_defeated() ? COLOR_PAIR_ID_MID_GREY : COLOR_PAIR_ID_WHITE;
    }
}

void TrainerMap::recalculate_cost_maps(const TerrainMap &terrain, const std::int8_t &pc_x, const std::int8_t &pc_y, std::int16_t *out_hiker, std::int16_t *out_rival) {
    this->calculate_cost_map(terrain, pc_x, pc_y, TRAVEL_TYPE_HIKER, out_hiker);
    this->calculate_cost_map(terrain, pc_x, pc_y, TRAVEL_TYPE_LAND, out_rival);
}