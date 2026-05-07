#ifndef _TRAINERS_H
#define _TRAINERS_H

#include <cstdint>
#include <cstddef>

#include "heap.h"
#include "terrain_map.h"
#include "pokemon.h"

#define infty INT16_MAX

class TrainerMap;

class Trainer {
public:
    Trainer(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, const TravelType &travel, TerrainMap &terrain, TrainerMap &map, const char map_character, const char *list_title, const char *defeated_message);
    virtual ~Trainer();

    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) = 0;

    const std::int16_t &get_serial_id() const;
    const std::int8_t &is_defeated() const;
    const std::int16_t get_position() const;
    const std::int8_t &get_position_x() const;
    const std::int8_t &get_position_y() const;
    const TravelType &get_travel_type() const;
    virtual TrainerType get_type() const = 0;

    virtual bool allow_flee() const { return false; }
    virtual bool allow_capture() const { return false; }
    bool has_living_pokemon() {
        for (Pokemon *p : pokemon) {
            if (p && p->get_health() > 0) {
                return true;
            }
        }
        return false;
    }

    void set_position(std::int8_t x, std::int8_t y);
    void defeat();

    const bool give_pokemon(Pokemon *pokemon);
    void give_random_pokemon(const std::int16_t &world_x, const std::int16_t &world_y, const bool &force_only_one);

    std::int8_t get_potion_count() {
        return potions;
    }
    bool use_potion(int idx) {
        if (pokemon[idx] && pokemon[idx]->get_health() > 0) {
            pokemon[idx]->heal(20);
            potions--;
            return true;
        }
        return false;
    }
    std::int8_t get_revive_count() {
        return revives;
    }
    bool use_revive(int idx) {
        if (pokemon[idx] && pokemon[idx]->get_health() <= 0) {
            pokemon[idx]->heal(pokemon[idx]->get_hits() / 2);
            revives--;
            return true;
        }
        return false;
    }
    std::int8_t get_pokeball_count() {
        return pokeballs;
    }
    bool use_pokeball(Trainer *opp, Pokemon *target) {
        if (opp->allow_capture()) {
            pokeballs--;
            Pokemon *duplicate = new Pokemon(*target);
            if (give_pokemon(duplicate)) {
                return true;
            }
            delete duplicate;
            return false;
        }
        return false;
    }
    void visit_store() {
        potions = 10;
        revives = 10;
        pokeballs = 10;
    }

    Pokemon **get_pokemon();

    const char SYMBOL;
    const char *TITLE;
    const char *DEFEATED_MESSAGE;
    const char *ENCOUNTER_TITLE;

protected:
    Trainer();
    TravelType travel_type;
    std::int8_t x, y, d, defeated;
    std::int16_t idx;
    Pokemon *pokemon[6] = { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };
    std::int8_t potions, revives, pokeballs;
};

class WildEncounter : public Trainer {
public:
    WildEncounter();
    virtual ~WildEncounter();

    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) override;
    virtual TrainerType get_type() const override { return TRAINER_TYPE_MAX; }

    virtual bool allow_flee() const override { return true; }
    virtual bool allow_capture() const override { return true; }
};

class TrainerPlayer : public Trainer {
public:
    TrainerPlayer(const std::int8_t &bx, const std::int8_t &by, TerrainMap &terrain, TrainerMap &map);

    virtual ~TrainerPlayer();
    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) override;
    virtual TrainerType get_type() const override { return TRAINER_TYPE_PLAYER; }
};

class TrainerHiker : public Trainer {
public:
    TrainerHiker(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map);

    virtual ~TrainerHiker();
    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) override;
    virtual TrainerType get_type() const override { return TRAINER_TYPE_HIKER; }
};

class TrainerRival : public Trainer {
public:
    TrainerRival(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map);
    
    virtual ~TrainerRival();
    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) override;
    virtual TrainerType get_type() const override { return TRAINER_TYPE_RIVAL; }
};

class TrainerPacer : public Trainer {
public:
    TrainerPacer(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, const bool &swimmer, TerrainMap &terrain, TrainerMap &map);
    
    virtual ~TrainerPacer();
    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) override;
    virtual TrainerType get_type() const override { return TRAINER_TYPE_PACER; }
};

class TrainerWanderer : public Trainer {
public:
    TrainerWanderer(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, const bool &swimmer, TerrainMap &terrain, TrainerMap &map);
    
    virtual ~TrainerWanderer();
    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) override;
    virtual TrainerType get_type() const override { return TRAINER_TYPE_WANDERER; }
};

class TrainerSentry : public Trainer {
public:
    TrainerSentry(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map);
    
    virtual ~TrainerSentry();
    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) override;
    virtual TrainerType get_type() const override { return TRAINER_TYPE_SENTRY; }
};

class TrainerExplorer : public Trainer {
public:
    TrainerExplorer(const std::int8_t &bx, const std::int8_t &by, const std::int16_t &serial, TerrainMap &terrain, TrainerMap &map);
    
    virtual ~TrainerExplorer();
    virtual std::int32_t ai(TerrainMap &terrain, TrainerMap &trainers, const std::int16_t * const costs) override;
    virtual TrainerType get_type() const override { return TRAINER_TYPE_EXPLORER; }
};

class TurnOrderNode {
public:
    TurnOrderNode() {
        hn = NULL;
        time = 0;
        trainer = nullptr;
    }
    ~TurnOrderNode() {}

    static std::int32_t compare(const void *k, const void *w) {
        const TurnOrderNode *ck = static_cast<const TurnOrderNode *>(k);
        const TurnOrderNode *cw = static_cast<const TurnOrderNode *>(w);
        if (ck->time == cw->time) {
            return (std::int32_t)(ck->trainer->get_serial_id() - cw->trainer->get_serial_id());
        }
        return (std::int32_t)(ck->time - cw->time);
    }

    heap_node_t *hn;
    std::int32_t time;
    Trainer *trainer;
};

class TrainerMap {
public:
    TrainerMap(TerrainMap &terrain, const std::int16_t &ntrainers, std::uint64_t seed, const std::int8_t pc_x, const std::int8_t pc_y);
    ~TrainerMap();

    const std::uint8_t &is_initialized() const { return initialized; }

    void add_trainer(Trainer *trainer, const std::int16_t &position);
    Trainer *get_trainer_at(const std::int16_t &position) const;
    Trainer *get_trainer_by_id(const std::int16_t &serial) const;

    std::int16_t get_tile_cost(const TravelType& traveller, const TileType &tile);

    std::int8_t move_trainer(const std::int16_t &at, const std::int16_t &to);
    void swap_trainers(const std::int16_t &at, const std::int16_t &to);

    const std::int16_t &get_number_of_trainers() const;
    heap_t &get_turn_queue();

    void get_as_drawable(unsigned int t[21][80], ColorPairID c[21][80]) const;

    void recalculate_cost_maps(const TerrainMap &terrain, const std::int8_t &pc_x, const std::int8_t &pc_y, std::int16_t *out_hiker, std::int16_t *out_rival);

private:
    class PathfindingNode {
    public:
        PathfindingNode() {
            hn = NULL;
            d = 0;
            x = y = 0;
        }
        ~PathfindingNode() {}

        static std::int32_t compare(const void *k, const void *w) {
            return (std::int32_t)(static_cast<const PathfindingNode *>(k))->d - (std::int32_t)(static_cast<const PathfindingNode *>(w))->d;
        }

        heap_node_t *hn;
        std::int16_t d;
        std::int8_t x, y;
    };

    Trainer *trainers[1680];
    std::uint8_t initialized = 0;

    std::int16_t num_trainers;
    heap_t turn_order;
    TurnOrderNode *nodes;

    std::uint64_t seed;

    const bool get_random_position(const TerrainMap &terrain, const std::uint64_t &s, const bool &can_be_water, std::int8_t &x, std::int8_t &y, TileType *tile);
    void calculate_cost_map(const TerrainMap &terrain, const std::int8_t &pc_x, const std::int8_t &pc_y, const TravelType &traveller, std::int16_t *out);
};

#endif