#ifndef _POKEMON_H
#define _POKEMON_H

#include "csv.h"

struct CombatResult {
    std::uint16_t damage;
    bool miss;
    bool critical_hit;
    int effectivity;
};

class Pokemon {
public:
    Pokemon(const uint32_t &id, const uint8_t lvl);
    Pokemon(const Pokemon &other);
    ~Pokemon();

    const CombatResult attack(Pokemon &defender, const CSVDataTypes::Move *move);
    void heal(int amt) {
        health = std::min(health + amt, (int)hits);
    }

    const std::string &get_name() const;
    const std::uint32_t get_type_1() const;
    const std::uint32_t get_type_2() const;

    const std::uint16_t get_health() const;
    const std::uint16_t get_hits() const;
    const std::uint16_t get_atk() const;
    const std::uint16_t get_satk() const;
    const std::uint16_t get_def() const;
    const std::uint16_t get_sdef() const;
    const std::uint16_t get_spd() const;
    const std::uint8_t get_level() const;
    const std::uint16_t get_experience() const;

    const CSVDataTypes::Move *get_move(const uint8_t &n) const;

    void add_exp(const uint32_t &amount);
    const bool &is_shiny() const;
    const bool &is_male() const;

private:
    const CSVDataTypes::Pokemon *D_POKEMON;
    const CSVDataTypes::PokemonSpecies *D_SPECIES;
    const CSVDataTypes::PokemonStat *D_STAT_HITS;
    const CSVDataTypes::PokemonStat *D_STAT_ATK;
    const CSVDataTypes::PokemonStat *D_STAT_SATK;
    const CSVDataTypes::PokemonStat *D_STAT_DEF;
    const CSVDataTypes::PokemonStat *D_STAT_SDEF;
    const CSVDataTypes::PokemonStat *D_STAT_SPD;
    const CSVDataTypes::Experience *D_EXPERIENCE;
    const CSVDataTypes::PokemonType *D_TYPE_1;
    const CSVDataTypes::PokemonType *D_TYPE_2;
    const CSVDataTypes::Move *D_MOVES[4] = { nullptr, nullptr, nullptr, nullptr };

    std::uint16_t health;

    std::uint16_t hits;
    std::uint8_t iv_hits;
    std::uint16_t atk;
    std::uint8_t iv_atk;
    std::uint16_t satk;
    std::uint8_t iv_satk;
    std::uint16_t def;
    std::uint8_t iv_def;
    std::uint16_t sdef;
    std::uint8_t iv_sdef;
    std::uint16_t spd;
    std::uint8_t iv_spd;
    std::uint8_t level;
    std::uint16_t experience;
    bool shiny;
    bool male;
};

#endif