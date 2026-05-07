#ifndef _CSV_H
#define _CSV_H

#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>

#define __new_csv_type__(type) \
CSVDataTypes::type parse_line_as_##type(std::ifstream &file, const bool &print_line); \

namespace CSVDataTypes {
    struct Pokemon {
        std::int32_t id;
        std::string identifier;
        std::int32_t species_id;
        std::int32_t height, weight;
        std::int32_t base_experience, order;
        bool is_default;
    };
    struct Move {
        std::int32_t id;
        std::string identifier;
        std::int32_t generation_id, type_id;
        std::int32_t power, pp, accuracy, priority, target_id;
        std::int32_t damage_class_id, effect_id, effect_chance;
        std::int32_t contest_type_id, contest_effect_id, super_contest_effect_id;
    };
    struct PokemonMove {
        std::int32_t pokemon_id;
        std::int32_t version_group_id;
        std::int32_t move_id, pokemon_move_method_id;
        std::int32_t level, order;
    };
    struct PokemonSpecies {
        std::int32_t id;
        std::string identifier;
        std::int32_t generation_id;
        std::int32_t evolves_from_species_id, evolution_chain_id;
        std::int32_t color_id, shape_id, habitat_id;
        std::int32_t gender_rate, capture_rate;
        std::int32_t base_happiness;
        bool is_baby;
        std::int32_t hatch_counter;
        bool has_gender_differences;
        std::int32_t growth_rate_id;
        bool forms_switchable;
        bool is_legendary, is_mythical;
        std::int32_t order, conquest_order;
    };
    struct Experience {
        std::int32_t growth_rate_id;
        std::int32_t level, experience;
    };
    struct TypeName {
        std::int32_t type_id;
        std::int32_t local_language_id;
        std::string name;
    };
    struct PokemonStat {
        std::int32_t pokemon_id;
        std::int32_t stat_id;
        std::int32_t base_stat, effort;
    };
    struct Stat {
        std::int32_t id;
        std::int32_t damage_class_id;
        std::string identifier;
        bool is_battle_only;
        std::int32_t game_index;
    };
    struct PokemonType {
        std::int32_t pokemon_id;
        std::int32_t type_id;
        std::int32_t slot;
    };
}

namespace CSV {
    enum Path {
        CSV_PATH_DEFAULT,
        CSV_PATH_HOME,
        CSV_PATH_MAX
    };

    void get_CSV_file(std::ifstream &f, const std::string &filename);

    __new_csv_type__(Pokemon);
    __new_csv_type__(Move);
    __new_csv_type__(PokemonMove);
    __new_csv_type__(PokemonSpecies);
    __new_csv_type__(Experience);
    __new_csv_type__(TypeName);
    __new_csv_type__(PokemonStat);
    __new_csv_type__(Stat);
    __new_csv_type__(PokemonType);
}

class Database {
public:
    ~Database();
    static Database *getInstance() {
        if (!Database::instance_) {
            Database::instance_ = new Database();
        }
        return Database::instance_;
    }
    static void end() {
        if (Database::instance_) {
            delete Database::instance_;
        }
    }

    bool read(const std::string &file);
    void load();

    const std::vector<CSVDataTypes::Pokemon>        &get_data_pokemon() const;
    const std::vector<CSVDataTypes::Move>           &get_data_moves() const;
    const std::vector<CSVDataTypes::PokemonMove>    &get_data_pokemon_moves() const;
    const std::vector<CSVDataTypes::PokemonSpecies> &get_data_pokemon_species() const;
    const std::vector<CSVDataTypes::Experience>     &get_data_experience() const;
    const std::vector<CSVDataTypes::TypeName>       &get_data_type_name() const;
    const std::vector<CSVDataTypes::PokemonStat>    &get_data_pokemon_stats() const;
    const std::vector<CSVDataTypes::Stat>           &get_data_stats() const;
    const std::vector<CSVDataTypes::PokemonType>    &get_data_pokemon_types() const;
private:
    Database();
    static Database *instance_;

    std::ifstream f;
    std::vector<CSVDataTypes::Pokemon> data_pokemon;
    std::vector<CSVDataTypes::Move> data_moves;
    std::vector<CSVDataTypes::PokemonMove> data_pokemon_moves;
    std::vector<CSVDataTypes::PokemonSpecies> data_pokemon_species;
    std::vector<CSVDataTypes::Experience> data_experience;
    std::vector<CSVDataTypes::TypeName> data_type_name;
    std::vector<CSVDataTypes::PokemonStat> data_pokemon_stats;
    std::vector<CSVDataTypes::Stat> data_stats;
    std::vector<CSVDataTypes::PokemonType> data_pokemon_types;
};

#endif