#include "pokemon.h"
#include <math.h>
#include <unordered_map>
#include <vector>

// speed up pokemon creation
static std::unordered_map<uint32_t, const CSVDataTypes::Pokemon*> r_pokemon;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonSpecies*> r_species;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonStat*> r_hits;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonStat*> r_atk;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonStat*> r_satk;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonStat*> r_def;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonStat*> r_sdef;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonStat*> r_spd;
static std::unordered_map<uint32_t, const CSVDataTypes::Experience*> r_experience;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonType*> r_type_1;
static std::unordered_map<uint32_t, const CSVDataTypes::PokemonType*> r_type_2;
static std::unordered_map<uint32_t, std::vector<const CSVDataTypes::PokemonMove*>> r_moveset; 
static const CSVDataTypes::Move *r_struggle = nullptr;
static std::unordered_map<uint32_t, const CSVDataTypes::Move *> r_moves;

Pokemon::Pokemon(const uint32_t &id, const uint8_t lvl) :
    D_POKEMON(nullptr), D_SPECIES(nullptr),
    D_STAT_HITS(nullptr), D_STAT_ATK(nullptr), D_STAT_SATK(nullptr), D_STAT_DEF(nullptr), D_STAT_SDEF(nullptr), D_STAT_SPD(nullptr),
    D_EXPERIENCE(nullptr),
    D_TYPE_1(nullptr), D_TYPE_2(nullptr),
    level(lvl),
    shiny(rand() % 8192 == 0),
    male(rand() & 1) {
    size_t i;
    std::uint32_t _id = id > 0 ? id : 1; // maybe this will fix it? >.<
    Database *db = Database::getInstance();

    if (!r_struggle) {
        for (i = 0; i < db->get_data_moves().size() - 1; i++) {
            const CSVDataTypes::Move &_move = db->get_data_moves().at(i);
            if (_move.id == 165) { // struggle
                r_struggle = &_move;
            }
            r_moves.insert({_move.id, &_move});
        }
    }

    auto it_pokemon = r_pokemon.find(_id);
    if (it_pokemon != r_pokemon.end()) {
        D_POKEMON = it_pokemon->second;
    }
    else {
        for (i = 0; i < db->get_data_pokemon().size() - 1; i++) {
            const CSVDataTypes::Pokemon &pokemon = db->get_data_pokemon().at(i);
            if ((std::uint32_t)pokemon.id == _id) {
                D_POKEMON = &pokemon;
                break;
            }
        }
        r_pokemon.insert({_id, D_POKEMON});
    }

    auto it_species = r_species.find(_id);
    if (it_species != r_species.end()) {
        D_SPECIES = it_species->second;
    }
    else {
        for (i = 0; i < db->get_data_pokemon_species().size() - 1; i++) {
            const CSVDataTypes::PokemonSpecies &species = db->get_data_pokemon_species().at(i);
            if ((std::uint32_t)species.id == _id) {
                D_SPECIES = &species;
                break;
            }
        }
        r_species.insert({_id, D_SPECIES});
    }

    auto it_stat_hits = r_hits.find(_id);
    auto it_stat_atk = r_atk.find(_id);
    auto it_stat_satk = r_satk.find(_id);
    auto it_stat_def = r_def.find(_id);
    auto it_stat_sdef = r_sdef.find(_id);
    auto it_stat_spd = r_spd.find(_id);
    if (it_stat_hits != r_hits.end() &&
        it_stat_atk  != r_atk.end() &&
        it_stat_satk != r_satk.end() &&
        it_stat_def  != r_def.end() &&
        it_stat_sdef != r_sdef.end() &&
        it_stat_spd  != r_spd.end()) {
            D_STAT_HITS = it_stat_hits->second;
            D_STAT_ATK  = it_stat_atk->second;
            D_STAT_SATK = it_stat_satk->second;
            D_STAT_DEF  = it_stat_def->second;
            D_STAT_SDEF = it_stat_sdef->second;
            D_STAT_SPD  = it_stat_spd->second;
    }
    else {
        for (i = 0; i < db->get_data_pokemon_stats().size() - 1; i++) {
            const CSVDataTypes::PokemonStat &stat = db->get_data_pokemon_stats().at(i);
            if ((std::uint32_t)stat.pokemon_id == _id) {
                switch (stat.stat_id) {
                    case 1:
                        D_STAT_HITS = &stat;
                        break;
                    case 2:
                        D_STAT_ATK = &stat;
                        break;
                    case 3:
                        D_STAT_DEF = &stat;
                        break;
                    case 4:
                        D_STAT_SATK = &stat;
                        break;
                    case 5:
                        D_STAT_SDEF = &stat;
                        break;
                    case 6:
                        D_STAT_SPD = &stat;
                }
            }
        }
        r_hits.insert({_id, D_STAT_HITS});
        r_atk.insert({_id, D_STAT_ATK});
        r_satk.insert({_id, D_STAT_SATK});
        r_def.insert({_id, D_STAT_DEF});
        r_sdef.insert({_id, D_STAT_SDEF});
        r_spd.insert({_id, D_STAT_SPD});
    }
    
    auto it_experience = r_experience.find(_id);
    if (it_experience != r_experience.end()) {
        D_EXPERIENCE = it_experience->second;
    }
    else {
        for (i = 0; i < db->get_data_experience().size() - 1; i++) {
            const CSVDataTypes::Experience &exp = db->get_data_experience().at(i);
            if (exp.growth_rate_id == D_SPECIES->growth_rate_id && exp.level == 1) {
                D_EXPERIENCE = &exp;
                break;
            }
        }
        r_experience.insert({_id, D_EXPERIENCE});
    }

    auto it_type_1 = r_type_1.find(_id);
    auto it_type_2 = r_type_2.find(_id);
    if (it_type_1 != r_type_1.end() && it_type_2 != r_type_2.end()) {
        D_TYPE_1 = it_type_1->second;
        D_TYPE_2 = it_type_2->second;
    }
    else {
        for (i = 0; i < db->get_data_pokemon_types().size() - 1; i++) {
            const CSVDataTypes::PokemonType &type = db->get_data_pokemon_types().at(i);
            if ((std::uint32_t)type.pokemon_id == _id) {
                if (type.slot == 1) {
                    D_TYPE_1 = &type;
                }
                else if (type.slot == 2) {
                    D_TYPE_2 = &type;
                }
            }
        }
        r_type_1.insert({_id, D_TYPE_1});
        r_type_2.insert({_id, D_TYPE_2});
    }

    auto it_lvlupmove = r_moveset.find(_id);
    std::vector<const CSVDataTypes::PokemonMove*> moveset;
    if (it_lvlupmove != r_moveset.end()) {
        moveset = it_lvlupmove->second;
    }
    else {
        for (i = 0; i < db->get_data_pokemon_moves().size() - 1; i++) {
            const CSVDataTypes::PokemonMove *pmove = &db->get_data_pokemon_moves().at(i);
            if (pmove->pokemon_id == D_SPECIES->id && pmove->pokemon_move_method_id == 1) {
                bool allow = true;
                for (const CSVDataTypes::PokemonMove *curmove : moveset) {
                    if (pmove->move_id == curmove->move_id) {
                        allow = false;
                        break;
                    }
                }
                if (allow) {
                    moveset.push_back(pmove);
                }
            }
        }
        r_moveset.insert({_id, moveset});
    }
    std::vector<const CSVDataTypes::Move*> level_up_moveset;
    for (const CSVDataTypes::PokemonMove *pmove : moveset) {
        if (pmove->level <= lvl) {
            level_up_moveset.push_back(r_moves.at(pmove->move_id));
        }
    }
    if (level_up_moveset.size() == 0) {
        D_MOVES[0] = r_struggle;
        D_MOVES[1] = nullptr;
        D_MOVES[2] = nullptr;
        D_MOVES[3] = nullptr;
    }
    else if (level_up_moveset.size() == 1) {
        D_MOVES[0] = level_up_moveset.at(0);
        D_MOVES[1] = nullptr;
        D_MOVES[2] = nullptr;
        D_MOVES[3] = nullptr;
    }
    else if (level_up_moveset.size() == 2) {
        D_MOVES[0] = level_up_moveset.at(0);
        D_MOVES[1] = level_up_moveset.at(1);
        D_MOVES[2] = nullptr;
        D_MOVES[3] = nullptr;
    }
    else {
        int move_idx_1 = rand() % level_up_moveset.size();
        int move_idx_2;
        do {
            move_idx_2 = rand() % level_up_moveset.size();
        } while (move_idx_2 == move_idx_1);
        D_MOVES[0] = level_up_moveset.at(move_idx_1);
        D_MOVES[1] = level_up_moveset.at(move_idx_2);
        D_MOVES[2] = nullptr;
        D_MOVES[3] = nullptr;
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

    health = hits;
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
    health = other.health;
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

float get_STAB(std::uint32_t type_a, std::uint32_t type_b, std::uint32_t type_m) {
    if ((type_a != UINT32_MAX && type_a == type_m) || (type_b != UINT32_MAX && type_b == type_m)) {
        return 1.5f;
    }
    return 1.0f;
}

std::uint8_t get_effectiveness(std::uint32_t type_a, std::uint32_t type_b, std::uint32_t type_m) {
    return 3;
}

const CombatResult Pokemon::attack(Pokemon &defender, const CSVDataTypes::Move *move) {
    CombatResult res = { 0, false, false, 0 };
    if (rand() % 100 > move->accuracy) {
        res.miss = true;
        return res;
    }
    res.effectivity = get_effectiveness(defender.get_type_1(), defender.get_type_2(), move->type_id);
    res.critical_hit = (rand() & 0xFF) < ((D_STAT_SPD->base_stat / 2) & 0xFF);
    float type_effectiveness[6] = { 0.0f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f };
    res.damage = std::max((int)round(
        (((0.4 * level + 2) * (float)(move->power == INT32_MAX ? 0 : move->power) * (float)atk / (float)defender.def) / 50.f + 2) *
        (res.critical_hit ? 1.5f : 1.0f) *
        ((rand() % 16 + 85.0f) / 100.f) *
        get_STAB(get_type_1(), get_type_2(), move->type_id) *
        type_effectiveness[res.effectivity]
    ), 1);
    defender.health = std::max(defender.health - res.damage, 0);
    return res;
}

const std::string &Pokemon::get_name() const {
    return D_POKEMON->identifier;
}

const std::uint32_t Pokemon::get_type_1() const {
    return D_TYPE_1->type_id;
}
const std::uint32_t Pokemon::get_type_2() const {
    return D_TYPE_2 ? D_TYPE_2->type_id : UINT32_MAX;
}

const std::uint16_t Pokemon::get_health() const {
    return health;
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