#include "pokemon.h"

Pokemon::Pokemon(const uint32_t &id, const uint8_t lvl) :
    level(lvl),
    shiny(rand() % 8192 == 0),
    male(rand() & 1) {
    size_t i;
    for (i = 0; i < Database::getInstance()->get_data_pokemon().size() - 1; i++) {
        CSVDataTypes::Pokemon pokemon = Database::getInstance()->get_data_pokemon().at(i);
        if ((std::uint32_t)pokemon.id == id) {
            D_POKEMON = &Database::getInstance()->get_data_pokemon().at(i);
        }
    }
    for (i = 0; i < Database::getInstance()->get_data_pokemon_species().size() - 1; i++) {
        CSVDataTypes::PokemonSpecies species = Database::getInstance()->get_data_pokemon_species().at(i);
        if ((std::uint32_t)species.id == id) {
            D_SPECIES = &Database::getInstance()->get_data_pokemon_species().at(i);
        }
    }
    for (i = 0; i < Database::getInstance()->get_data_pokemon_stats().size() - 1; i++) {
        CSVDataTypes::PokemonStat stat = Database::getInstance()->get_data_pokemon_stats().at(i);
        if ((std::uint32_t)stat.pokemon_id == id) {
            switch (stat.stat_id) {
                case 1:
                    D_STAT_HITS = &Database::getInstance()->get_data_pokemon_stats().at(i);
                    break;
                case 2:
                    D_STAT_ATK = &Database::getInstance()->get_data_pokemon_stats().at(i);
                    break;
                case 3:
                    D_STAT_DEF = &Database::getInstance()->get_data_pokemon_stats().at(i);
                    break;
                case 4:
                    D_STAT_SATK = &Database::getInstance()->get_data_pokemon_stats().at(i);
                    break;
                case 5:
                    D_STAT_SDEF = &Database::getInstance()->get_data_pokemon_stats().at(i);
                    break;
                case 6:
                    D_STAT_SPD = &Database::getInstance()->get_data_pokemon_stats().at(i);
            }
        }
    }
    for (i = 0; i < Database::getInstance()->get_data_experience().size() - 1; i++) {
        CSVDataTypes::Experience exp = Database::getInstance()->get_data_experience().at(i);
        if (exp.growth_rate_id == D_SPECIES->growth_rate_id && exp.level == 1) {
            D_EXPERIENCE = &Database::getInstance()->get_data_experience().at(i);
        }
    }
    D_TYPE_1 = nullptr;
    D_TYPE_2 = nullptr;
    for (i = 0; i < Database::getInstance()->get_data_pokemon_types().size() - 1; i++) {
        CSVDataTypes::PokemonType type = Database::getInstance()->get_data_pokemon_types().at(i);
        if ((std::uint32_t)type.pokemon_id == id) {
            if (type.slot == 1) {
                D_TYPE_1 = &Database::getInstance()->get_data_pokemon_types().at(i);
            }
            else if (type.slot == 2) {
                D_TYPE_2 = &Database::getInstance()->get_data_pokemon_types().at(i);
            }
        }
    }

    std::vector<size_t> level_up_moveset;
    for (i = 0; i < Database::getInstance()->get_data_pokemon_moves().size() - 1; i++) {
        CSVDataTypes::PokemonMove pmove = Database::getInstance()->get_data_pokemon_moves().at(i);
        if (pmove.pokemon_id == D_POKEMON->species_id && pmove.pokemon_move_method_id == 1 && pmove.level <= lvl) {
            level_up_moveset.push_back(i);
        }
    }
    if (level_up_moveset.size() == 0) {
        for (i = 0; i < Database::getInstance()->get_data_moves().size() - 1; i++) {
            CSVDataTypes::Move move = Database::getInstance()->get_data_moves().at(i);
            if (move.id == 165) {
                D_MOVES[0] = &Database::getInstance()->get_data_moves().at(i);
                break;
            }
        }
    }
    else if (level_up_moveset.size() == 1) {
        for (i = 0; i < Database::getInstance()->get_data_moves().size() - 1; i++) {
            CSVDataTypes::Move move = Database::getInstance()->get_data_moves().at(i);
            if (move.id == Database::getInstance()->get_data_pokemon_moves().at(level_up_moveset.at(0)).move_id) {
                D_MOVES[0] = &Database::getInstance()->get_data_moves().at(i);
                break;
            }
        }
    }
    else if (level_up_moveset.size() == 2) {
        for (i = 0; i < Database::getInstance()->get_data_moves().size() - 1; i++) {
            CSVDataTypes::Move move = Database::getInstance()->get_data_moves().at(i);
            if (move.id == Database::getInstance()->get_data_pokemon_moves().at(level_up_moveset.at(0)).move_id) {
                D_MOVES[0] = &Database::getInstance()->get_data_moves().at(i);
            }
            else if (move.id == Database::getInstance()->get_data_pokemon_moves().at(level_up_moveset.at(1)).move_id) {
                D_MOVES[1] = &Database::getInstance()->get_data_moves().at(i);
            }
        }
    }
    else {
        size_t id_0, id_1;
        id_0 = rand() % level_up_moveset.size();
        do {
            id_1 = rand() % level_up_moveset.size();
        } while (id_0 == id_1);
        int32_t mid_0 = Database::getInstance()->get_data_pokemon_moves().at(level_up_moveset.at(id_0)).move_id;
        int32_t mid_1 = Database::getInstance()->get_data_pokemon_moves().at(level_up_moveset.at(id_1)).move_id;
        for (i = 0; i < Database::getInstance()->get_data_moves().size() - 1; i++) {
            CSVDataTypes::Move move = Database::getInstance()->get_data_moves().at(i);
            if (move.id == mid_0) {
                D_MOVES[0] = &Database::getInstance()->get_data_moves().at(i);
            }
            else if (move.id == mid_1) {
                D_MOVES[1] = &Database::getInstance()->get_data_moves().at(i);
            }
        }
    }

    iv_hits = rand() % 16;
    iv_atk = rand() % 16;
    iv_satk = rand() % 16;
    iv_def = rand() % 16;
    iv_sdef = rand() % 16;
    iv_spd = rand() % 16;

    hits = ((D_STAT_HITS->base_stat + iv_hits) * 2 * level / 100) + level + 10;
    atk = ((D_STAT_ATK->base_stat + iv_atk) * 2 * level / 100) + 5;
    satk = ((D_STAT_SATK->base_stat + iv_satk) * 2 * level / 100) + 5;
    def = ((D_STAT_DEF->base_stat + iv_def) * 2 * level / 100) + 5;
    sdef = ((D_STAT_SDEF->base_stat + iv_sdef) * 2 * level / 100) + 5;
    spd = ((D_STAT_SPD->base_stat + iv_spd) * 2 * level / 100) + 5;

    experience = 0;
}

Pokemon::Pokemon(const Pokemon &other) {
    // point data references to the same positions
    D_POKEMON = other.D_POKEMON;
    D_SPECIES = other.D_SPECIES;
    D_STAT_HITS = other.D_STAT_HITS;
    D_STAT_ATK = other.D_STAT_ATK;
    D_STAT_SATK = other.D_STAT_SATK;
    D_STAT_DEF = other.D_STAT_DEF;
    D_STAT_SDEF = other.D_STAT_SDEF;
    D_STAT_SPD = other.D_STAT_SPD;
    D_EXPERIENCE = other.D_EXPERIENCE;
    D_TYPE_1 = other.D_TYPE_1;
    D_TYPE_2 = other.D_TYPE_2;
    D_MOVES[0] = other.D_MOVES[0];
    D_MOVES[1] = other.D_MOVES[1];
    D_MOVES[2] = other.D_MOVES[2];
    D_MOVES[3] = other.D_MOVES[3];

    // copy over the raw values
    hits = other.hits;
    iv_hits = other.iv_hits;
    atk = other.atk;
    iv_atk = other.iv_atk;
    satk = other.satk;
    iv_satk = other.iv_satk;
    def = other.def;
    iv_def = other.iv_def;
    sdef = other.sdef;
    iv_sdef = other.iv_sdef;
    spd = other.spd;
    iv_spd = other.iv_spd;
    level = other.level;
    experience = other.experience;
    shiny = other.shiny;
    male = other.male;
}

Pokemon::~Pokemon() {}

const std::string &Pokemon::get_name() const {
    return D_POKEMON->identifier;
}

const std::uint32_t Pokemon::get_type_1() const {
    return D_TYPE_1->type_id;
}
const std::uint32_t Pokemon::get_type_2() const {
    return D_TYPE_2 ? D_TYPE_2->type_id : UINT32_MAX;
}

const std::uint16_t Pokemon::get_hits() const {
    return hits;
}
const std::uint16_t Pokemon::get_atk() const {
    return atk;
}
const std::uint16_t Pokemon::get_satk() const {
    return satk;
}
const std::uint16_t Pokemon::get_def() const {
    return def;
}
const std::uint16_t Pokemon::get_sdef() const {
    return sdef;
}
const std::uint16_t Pokemon::get_spd() const {
    return spd;
}
const std::uint8_t Pokemon::get_level() const {
    return level;
}
const std::uint16_t Pokemon::get_experience() const {
    return experience;
}

const CSVDataTypes::Move *Pokemon::get_move(const uint8_t &n) const {
    return D_MOVES[n & 3];
}

void Pokemon::add_exp(const uint32_t &amount) {
    experience += amount;
    while (level < 100 && experience >= D_EXPERIENCE->experience) {
        experience -= D_EXPERIENCE->experience;
        level += 1;
        D_EXPERIENCE++;

        hits = ((D_STAT_HITS->base_stat + iv_hits) * 2 * level / 100) + level + 10;
        atk = ((D_STAT_ATK->base_stat + iv_atk) * 2 * level / 100) + 5;
        satk = ((D_STAT_SATK->base_stat + iv_satk) * 2 * level / 100) + 5;
        def = ((D_STAT_DEF->base_stat + iv_def) * 2 * level / 100) + 5;
        sdef = ((D_STAT_SDEF->base_stat + iv_sdef) * 2 * level / 100) + 5;
        spd = ((D_STAT_SPD->base_stat + iv_spd) * 2 * level / 100) + 5;
    }
    if (level >= 100) {
        experience = 0;
    }
}

const bool &Pokemon::is_male() const {
    return male;
}

const bool &Pokemon::is_shiny() const {
    return shiny;
}