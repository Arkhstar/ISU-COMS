#include "csv.h"

#include <unistd.h>
#include <string>
#include <sstream>
#include <limits.h>

#define __header_parse_(type) CSVDataTypes::type CSV::parse_line_as_##type(std::ifstream &file, const bool &print_line)

#define __get_items__ \
std::string line; \
std::getline(file, line); \
std::vector<std::string> items = get_items_from_line(line);

#define __print_line__ \
if (print_line) { \
    std::cout << line << std::endl; \
}

#define __get_int_or_empty__(index) items.at(index).empty() ? INT32_MAX : std::stoi(items.at(index))
#define __get_bool__(index) (__get_int_or_empty__(index) > 0)

const std::string compute_path(CSV::Path path) {
    std::string filepath = "";
    switch (path) {
    case CSV::Path::CSV_PATH_DEFAULT:
        filepath = "/share/cs327";
        break;
    case CSV::Path::CSV_PATH_HOME:
        (filepath = getenv("HOME")) += "/.poke327";
        break;
    default:
        filepath = "";
    }
    filepath += "/pokedex/pokedex/data/csv/";
    return filepath;
}

void CSV::get_CSV_file(std::ifstream &f, const std::string &filename) {
    if (f.is_open()) {
        f.close();
    }
    CSV::Path fpathtype = CSV::Path::CSV_PATH_DEFAULT;
    do {
        f = std::ifstream(compute_path(fpathtype) + filename + ".csv", std::ios::in);
        fpathtype = (CSV::Path)(((int)fpathtype) + 1);
    } while (!f.is_open() && fpathtype < CSV::Path::CSV_PATH_MAX);
    std::string __;
    std::getline(f, __); // remove the header line
}

std::vector<std::string> get_items_from_line(const std::string &raw_line) {
    std::vector<std::string> items;
    std::string item;
    std::stringstream string_stream(raw_line);
    while (std::getline(string_stream, item, ',')) {
        items.push_back(item);
    }
    return items;
}

__header_parse_(Pokemon) {
    __get_items__
    if (items.size() != 8) {
        return {
            INT32_MAX,
            "",
            INT32_MAX,
            INT32_MAX, INT32_MAX,
            INT32_MAX, INT32_MAX,
            true
        };
    }
    __print_line__
    CSVDataTypes::Pokemon data;
    data.id = __get_int_or_empty__(0);
    data.identifier = items.at(1);
    data.species_id = __get_int_or_empty__(2);
    data.height = __get_int_or_empty__(3);
    data.weight = __get_int_or_empty__(4);
    data.base_experience = __get_int_or_empty__(5);
    data.order = __get_int_or_empty__(6);
    data.is_default = __get_bool__(7);
    return data;
}

__header_parse_(Move) {
    __get_items__
    if (items.size() != 15) {
        return {
            INT32_MAX,
            "",
            INT32_MAX, INT32_MAX,
            INT32_MAX, INT32_MAX, INT32_MAX, INT32_MAX, INT32_MAX,
            INT32_MAX, INT32_MAX, INT32_MAX,
            INT32_MAX, INT32_MAX, INT32_MAX
        };
    }
    __print_line__
    CSVDataTypes::Move data;
    data.id = __get_int_or_empty__(0);
    data.identifier = items.at(1);
    data.generation_id = __get_int_or_empty__(2);
    data.type_id = __get_int_or_empty__(3);
    data.power = __get_int_or_empty__(4);
    data.pp = __get_int_or_empty__(5);
    data.accuracy = __get_int_or_empty__(6);
    data.priority = __get_int_or_empty__(7);
    data.target_id = __get_int_or_empty__(8);
    data.damage_class_id = __get_int_or_empty__(9);
    data.effect_id = __get_int_or_empty__(10);
    data.effect_chance = __get_int_or_empty__(11);
    data.contest_type_id = __get_int_or_empty__(12);
    data.contest_effect_id = __get_int_or_empty__(13);
    data.super_contest_effect_id = __get_int_or_empty__(14);
    return data;
}

__header_parse_(PokemonMove) {
    __get_items__
    if (items.size() != 6) {
        return {
            INT32_MAX,
            INT32_MAX,
            INT32_MAX, INT32_MAX,
            INT32_MAX, INT32_MAX
        };
    }
    __print_line__
    CSVDataTypes::PokemonMove data;
    data.pokemon_id = __get_int_or_empty__(0);
    data.version_group_id = __get_int_or_empty__(1);
    data.move_id = __get_int_or_empty__(2);
    data.pokemon_move_method_id = __get_int_or_empty__(3);
    data.level = __get_int_or_empty__(4);
    data.order = __get_int_or_empty__(5);
    return data;
}

__header_parse_(PokemonSpecies) {
    __get_items__
    if (items.size() != 20) {
        return {
            INT32_MAX,
            "",
            INT32_MAX,
            INT32_MAX, INT32_MAX,
            INT32_MAX, INT32_MAX, INT32_MAX,
            INT32_MAX, INT32_MAX,
            INT32_MAX,
            true,
            INT32_MAX,
            true,
            INT32_MAX,
            true,
            true, true,
            INT32_MAX, INT32_MAX
        };
    }
    __print_line__
    CSVDataTypes::PokemonSpecies data;
    data.id = __get_int_or_empty__(0);
    data.identifier = items.at(1);
    data.generation_id = __get_int_or_empty__(2);
    data.evolves_from_species_id = __get_int_or_empty__(3);
    data.evolution_chain_id = __get_int_or_empty__(4);
    data.color_id = __get_int_or_empty__(5);
    data.shape_id = __get_int_or_empty__(6);
    data.habitat_id = __get_int_or_empty__(7);
    data.gender_rate = __get_int_or_empty__(8);
    data.capture_rate = __get_int_or_empty__(9);
    data.base_happiness = __get_int_or_empty__(10);
    data.is_baby = __get_bool__(11);
    data.hatch_counter = __get_int_or_empty__(12);
    data.has_gender_differences = __get_bool__(13);
    data.growth_rate_id = __get_int_or_empty__(14);
    data.forms_switchable = __get_bool__(15);
    data.is_legendary = __get_bool__(16);
    data.is_mythical = __get_bool__(17);
    data.order = __get_int_or_empty__(18);
    data.conquest_order = __get_int_or_empty__(19);
    return data;
}

__header_parse_(Experience) {
    __get_items__
    if (items.size() != 3) {
        return {
            INT32_MAX,
            INT32_MAX, INT32_MAX
        };
    }
    __print_line__
    CSVDataTypes::Experience data;
    data.growth_rate_id = __get_int_or_empty__(0);
    data.level = __get_int_or_empty__(1);
    data.experience = __get_int_or_empty__(2);
    return data;
}

__header_parse_(TypeName) {
    __get_items__
    if (items.size() != 3) {
        return {
            INT32_MAX,
            INT32_MAX,
            ""
        };
    }
    __print_line__
    CSVDataTypes::TypeName data;
    data.type_id = __get_int_or_empty__(0);
    data.local_language_id = __get_int_or_empty__(1);
    data.name = items.at(2);
    return data;
}

__header_parse_(PokemonStat) {
    __get_items__
    if (items.size() != 4) {
        return {
            INT32_MAX,
            INT32_MAX,
            INT32_MAX, INT32_MAX
        };
    }
    __print_line__
    CSVDataTypes::PokemonStat data;
    data.pokemon_id = __get_int_or_empty__(0);
    data.stat_id = __get_int_or_empty__(1);
    data.base_stat = __get_int_or_empty__(2);
    data.effort = __get_int_or_empty__(3);
    return data;
}

__header_parse_(Stat) {
    __get_items__
    if (items.size() != 5) {
        return {
            INT32_MAX,
            INT32_MAX,
            "",
            true,
            INT32_MAX
        };
    }
    __print_line__
    CSVDataTypes::Stat data;
    data.id = __get_int_or_empty__(0);
    data.damage_class_id = __get_int_or_empty__(1);
    data.identifier = items.at(2);
    data.is_battle_only = __get_bool__(3);
    data.game_index = __get_int_or_empty__(4);
    return data;
}

__header_parse_(PokemonType) {
    __get_items__
    if (items.size() != 3) {
        return {
            INT32_MAX,
            INT32_MAX,
            INT32_MAX
        };
    }
    __print_line__
    CSVDataTypes::PokemonType data;
    data.pokemon_id = __get_int_or_empty__(0);
    data.type_id = __get_int_or_empty__(1);
    data.slot = __get_int_or_empty__(2);
    return data;
}