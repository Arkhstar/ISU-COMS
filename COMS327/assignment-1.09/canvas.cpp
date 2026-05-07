#include "canvas.h"

#include <cstddef>
#include <cstring>
#include <cmath>
#include <ctime>
#include <unistd.h>
#include <cstdlib>
#include <stdio.h>

std::int16_t new_custom_color(const std::uint8_t r, const std::uint8_t g, const std::uint8_t b) {
    static std::int16_t color_id = COLOR_WHITE;
    init_color(++color_id, (int)(r * 3.90625), (int)(g * 3.90625), (int)(b * 3.90625));
    return color_id;
}
void init_color_pairs() {
    std::int16_t black = new_custom_color(0x00, 0x00, 0x00);
    std::int16_t dark_grey = new_custom_color(0x62, 0x62, 0x62);
    std::int16_t mid_grey = new_custom_color(0x89, 0x89, 0x89);
    std::int16_t light_grey = new_custom_color(0xAD, 0xAD, 0xAD);
    std::int16_t white = new_custom_color(0xFF, 0xFF, 0xFF);
    std::int16_t dark_red = new_custom_color(0x9F, 0x4E, 0x44);
    std::int16_t light_red = new_custom_color(0xCB, 0x7E, 0x75);
    std::int16_t dark_orange = new_custom_color(0x6D, 0x54, 0x12);
    std::int16_t light_orange = new_custom_color(0xA1, 0x68, 0x3C);
    std::int16_t yellow = new_custom_color(0xC9, 0xD4, 0x87);
    std::int16_t light_green = new_custom_color(0x9A, 0xE2, 0x9B);
    std::int16_t dark_green = new_custom_color(0x5C, 0xAB, 0x5E);
    std::int16_t blue = new_custom_color(0x6A, 0xBF, 0xC6);
    std::int16_t light_violet = new_custom_color(0x88, 0x7E, 0xCB);
    std::int16_t dark_violet = new_custom_color(0x50, 0x45, 0x9B);
    std::int16_t pink = new_custom_color(0xA0, 0x57, 0xA3);
    init_pair(COLOR_PAIR_ID_BLACK, black, black);
    init_pair(COLOR_PAIR_ID_DARK_GREY, dark_grey, black);
    init_pair(COLOR_PAIR_ID_MID_GREY, mid_grey, black);
    init_pair(COLOR_PAIR_ID_LIGHT_GREY, light_grey, black);
    init_pair(COLOR_PAIR_ID_WHITE, white, black);
    init_pair(COLOR_PAIR_ID_DARK_RED, dark_red, black);
    init_pair(COLOR_PAIR_ID_LIGHT_RED, light_red, black);
    init_pair(COLOR_PAIR_ID_DARK_ORANGE, dark_orange, black);
    init_pair(COLOR_PAIR_ID_LIGHT_ORANGE, light_orange, black);
    init_pair(COLOR_PAIR_ID_YELLOW, yellow, black);
    init_pair(COLOR_PAIR_ID_LIGHT_GREEN, light_green, black);
    init_pair(COLOR_PAIR_ID_DARK_GREEN, dark_green, black);
    init_pair(COLOR_PAIR_ID_BLUE, blue, black);
    init_pair(COLOR_PAIR_ID_LIGHT_VIOLET, light_violet, black);
    init_pair(COLOR_PAIR_ID_DARK_VIOLET, dark_violet, black);
    init_pair(COLOR_PAIR_ID_PINK, pink, black);
}

Canvas::Canvas() {
    initscr();
    raw();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    start_color();
    init_color_pairs();
    this->cls(COLOR_PAIR_ID_BLACK);
    this->render();
}

Canvas::~Canvas() {
    endwin();
}

void Canvas::draw_char(const unsigned int &x, const unsigned int &y, const chtype character, const ColorPairID color) {
    if (this->colors[y][x] == color && this->viewport[y][x] == character) {
        return;
    }
    this->colors[y][x] = color;
    this->viewport[y][x] = character;
}

void Canvas::draw_string(const unsigned int &x, const unsigned int &y, const char *str, const ColorPairID color) {
    int len = strlen(str);
    int i;
    for (i = 0; i < len; i++) {
        this->draw_char((x + i) % 80, y, str[i], color);
    }
}

void Canvas::cls(const ColorPairID color) {
    unsigned int x, y;
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 80; x++) {
           this->draw_char(x, y, ' ', color);
        }
    }
}

void Canvas::flush() {
    int x, y;
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 80; x++) {
            mvaddch(y, x, (chtype)viewport[y][x] | COLOR_PAIR(colors[y][x]));
        }
    }
}

void Canvas::render() {
    this->flush();
    refresh();
}

void Canvas::draw_border() {
    std::int8_t i;
    for (i = 1; i < 79; i++) {
        this->draw_char(i, 0, ACS_HLINE, COLOR_PAIR_ID_DARK_GREY);
        this->draw_char(i, 23, ACS_HLINE, COLOR_PAIR_ID_DARK_GREY);
    }
    for (i = 1; i < 23; i++) {
        this->draw_char(0, i, ACS_VLINE, COLOR_PAIR_ID_DARK_GREY);
        this->draw_char(79, i, ACS_VLINE, COLOR_PAIR_ID_DARK_GREY);
    }
    this->draw_char(0, 0, ACS_ULCORNER, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(0, 23, ACS_LLCORNER, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(79, 23, ACS_LRCORNER, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(79, 0, ACS_URCORNER, COLOR_PAIR_ID_DARK_GREY);
}

void Canvas::draw_screen_map(
const TerrainMap &terrain, const TrainerMap& trainers,
const char *debug_message,
const int &world_x, const int &world_y) {
    int x, y;
    int msg_len;
    char buffer[11];
    chtype map[21][80];
    ColorPairID color[21][80];

    terrain.get_as_drawable(map, color);
    trainers.get_as_drawable(map, color);
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            this->draw_char(x, y + 1, map[y][x], color[y][x]);
        }
    }

    msg_len = std::strlen(debug_message);
    this->draw_string(0, 0, debug_message, COLOR_PAIR_ID_MID_GREY);
    for (x = 79; x >= msg_len; x--) { // clear the rest of the bar
        this->draw_char(x, 0, ' ', COLOR_PAIR_ID_BLACK);
    }

    this->draw_string(0, 22, "Current Position: [           x          ]", COLOR_PAIR_ID_MID_GREY);
    this->draw_string(24, 22, world_y <= 200 ? "North" : "South", COLOR_PAIR_ID_LIGHT_RED);
    this->draw_string(36, 22, world_x >= 200 ? "East" : "West", COLOR_PAIR_ID_LIGHT_RED);

    snprintf(buffer, sizeof (buffer), "%4d", abs(world_y - 200));
    this->draw_string(19, 22, buffer, COLOR_PAIR_ID_WHITE);
    snprintf(buffer, sizeof (buffer), "%4d", abs(world_x - 200));
    this->draw_string(31, 22, buffer, COLOR_PAIR_ID_WHITE);

    static std::uint16_t frame_counter = 0;
    static std::uint8_t pokemon_index = 0;
    if ((++frame_counter & 0xF) == 0xF) { // cycle through the players current pokemon every 16th frame
        pokemon_index = (pokemon_index + 1) % 6;
    }
    Pokemon *p;
    while ((p = trainers.get_trainer_by_id(0)->get_pokemon()[pokemon_index]) == nullptr) {
        pokemon_index = (pokemon_index + 1) % 6; // we know the player will always have at least one pokemon
    }
    this->draw_string(0, 23, "                                                                                ", COLOR_PAIR_ID_BLACK);
    this->draw_string(0, 23, p->get_name().c_str(), p->get_health() > 0 ? (p->is_male() ? COLOR_PAIR_ID_PINK : COLOR_PAIR_ID_BLUE) : COLOR_PAIR_ID_DARK_GREY);
    this->draw_string(15, 23, "HP", COLOR_PAIR_ID_LIGHT_GREY);
    this->draw_char(23, 23, '/', COLOR_PAIR_ID_LIGHT_GREY);
    snprintf(buffer, sizeof (buffer), "%5d", p->get_health());
    this->draw_string(18, 23, buffer, COLOR_PAIR_ID_LIGHT_GREY);
    snprintf(buffer, sizeof (buffer), "%5d", p->get_hits());
    this->draw_string(24, 23, buffer, COLOR_PAIR_ID_LIGHT_GREY);
}

void Canvas::draw_screen_trainer_list(const TrainerMap &trainers, const std::int16_t &scroll) {
    std::int16_t i;
    std::int8_t y, offx, offy;
    char buffer[4];
    Trainer *current;
    Trainer *pc;
    ColorPairID color;

    pc = trainers.get_trainer_by_id(0);

    i = scroll;
    for (y = 3; y < 19; y++) {
        this->draw_string(22, y, "                                    ", COLOR_PAIR_ID_BLACK);
    }
    this->draw_char(22, 3, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(22, 18, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(57, 18, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(57, 3, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    this->draw_string(29, 4, "Trainers in the Locale", COLOR_PAIR_ID_WHITE);
    this->draw_string(30, 17, "Press [esc] to Close", COLOR_PAIR_ID_LIGHT_GREY);

    y = 6;
    while (i < 10 + scroll && i < trainers.get_number_of_trainers()) {
        current = trainers.get_trainer_by_id(i + 1);
        color = current->is_defeated() ? COLOR_PAIR_ID_MID_GREY : COLOR_PAIR_ID_WHITE;

        this->draw_string(24, y, current->TITLE, color);
        this->draw_char(33, y, current->SYMBOL, color);
        this->draw_char(34, y, ':', color);

        offx = pc->get_position_x() - current->get_position_x();
        offy = pc->get_position_y() - current->get_position_y();

        snprintf(buffer, sizeof (buffer), "%2d", abs(offy));
        this->draw_string(36, y, buffer, color);
        snprintf(buffer, sizeof (buffer), "%2d", abs(offx));
        this->draw_string(49, y, buffer, color);

        this->draw_string(39, y, offy >= 0 ? "North and" : "South and", color);
        this->draw_string(52, y, offx <= 0 ? "East" : "West", color);

        i++;
        y++;
    }
}

void Canvas::draw_screen_bag(TrainerPlayer *player, int selection) {
    std::int8_t y;
    char longbuffer[33];

    for (y = 3; y < 19; y++) {
        this->draw_string(22, y, "                                    ", COLOR_PAIR_ID_BLACK);
    }
    this->draw_char(22, 3, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(22, 18, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(57, 18, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    this->draw_char(57, 3, ACS_DIAMOND, COLOR_PAIR_ID_DARK_GREY);
    this->draw_string(35, 4, "Inventory", COLOR_PAIR_ID_WHITE);

    if (selection < 0 || selection >= 3) {
        this->draw_string(24, 6, "[1] :", COLOR_PAIR_ID_WHITE);
        this->draw_string(24, 7, "[2] :", COLOR_PAIR_ID_WHITE);
        this->draw_string(30, 17, "Press [esc] to Close", COLOR_PAIR_ID_LIGHT_GREY);
    }
    else {
        this->draw_char(25, 6 + selection, '>', COLOR_PAIR_ID_WHITE);
        this->draw_string(30, 17, "Press [esc] to Cancel", COLOR_PAIR_ID_LIGHT_GREY);
    }
    this->draw_string(30, 6, "  Potions", COLOR_PAIR_ID_WHITE);
    snprintf(longbuffer, sizeof (longbuffer), "x%3d", player->get_potion_count());
    this->draw_string(52, 6, longbuffer, COLOR_PAIR_ID_WHITE);
    this->draw_string(30, 7, "  Revives", COLOR_PAIR_ID_WHITE);
    snprintf(longbuffer, sizeof (longbuffer), "x%3d", player->get_revive_count());
    this->draw_string(52, 7, longbuffer, COLOR_PAIR_ID_WHITE);
    this->draw_string(30, 8, "Pokeballs", COLOR_PAIR_ID_WHITE);
    snprintf(longbuffer, sizeof (longbuffer), "x%3d", player->get_pokeball_count());
    this->draw_string(52, 8, longbuffer, COLOR_PAIR_ID_WHITE);

    Pokemon *p;
    for (y = 0; y < 6; y++) {
        p = player->get_pokemon()[y];
        if (!p) {
            continue;
        }
        if (selection >= 0 && selection < 3) {
            snprintf(longbuffer, sizeof (longbuffer), "[%d] : %s (%5d/%5d)", y+1, p->get_name().substr(0, 10).c_str(), p->get_health(), p->get_hits());
            this->draw_string(25, 10 + y, longbuffer, COLOR_PAIR_ID_WHITE);
        }
        else {
            snprintf(longbuffer, sizeof (longbuffer), "%s (%5d/%5d)", p->get_name().substr(0, 10).c_str(), p->get_health(), p->get_hits());
            this->draw_string(31, 10 + y, longbuffer, COLOR_PAIR_ID_WHITE);
        }
    }
}

void Canvas::draw_screen_center() {
    this->draw_border();
    this->draw_string(25, 1, "Welcome to the Pokemon Center!", COLOR_PAIR_ID_WHITE);
    this->draw_string(1, 22, "Press [<] to Leave.", COLOR_PAIR_ID_LIGHT_GREY);
    this->draw_string(25, 12, "Your Pokemon have been healed!", COLOR_PAIR_ID_DARK_RED);
}

void Canvas::draw_screen_market() {
    this->draw_border();
    this->draw_string(28, 1, "Welcome to the PokeMart!", COLOR_PAIR_ID_WHITE);
    this->draw_string(1, 22, "Press [<] to Leave.", COLOR_PAIR_ID_LIGHT_GREY);
    this->draw_string(24, 12, "Your Items have been recovered!", COLOR_PAIR_ID_DARK_VIOLET);
}

void Canvas::draw_screen_battle(TrainerPlayer *player, Trainer *opponent, Pokemon *player_pokemon, Pokemon *opponent_pokemon, int state) {
    int i;
    char buffer[32];

    this->cls(COLOR_PAIR_ID_BLACK);

    // Draw action bar
    for (i = 0; i < 80; i++) {
        this->draw_char(i, 20, '_', COLOR_PAIR_ID_DARK_GREY);
    }

    snprintf(buffer, sizeof(buffer), "Menu:=0x%02X", state);
    this->draw_string(0, 23, buffer, COLOR_PAIR_ID_BLACK); // hidden debug

    if (state == 0x00) {
        this->draw_string(0, 22, "          [1] : Fight     [2] : Bag                       [4] : Pkmn            ", COLOR_PAIR_ID_WHITE);
        this->draw_string(42, 22, "[3] : Flee", opponent->allow_flee() ? COLOR_PAIR_ID_WHITE : COLOR_PAIR_ID_DARK_GREY);
    }
    else if (state == 0x10) {
        if (player_pokemon->get_move(0)) {
            this->draw_string(1, 22, "[1] :", COLOR_PAIR_ID_WHITE);
            this->draw_string(7, 22, player_pokemon->get_move(0)->identifier.c_str(), COLOR_PAIR_ID_WHITE);
        }
        if (player_pokemon->get_move(1)) {
            this->draw_string(21, 22, "[2] :", COLOR_PAIR_ID_WHITE);
            this->draw_string(27, 22, player_pokemon->get_move(1)->identifier.c_str(), COLOR_PAIR_ID_WHITE);
        }
        if (player_pokemon->get_move(2)) {
            this->draw_string(41, 22, "[3] :", COLOR_PAIR_ID_WHITE);
            this->draw_string(47, 22, player_pokemon->get_move(2)->identifier.c_str(), COLOR_PAIR_ID_WHITE);
        }
        if (player_pokemon->get_move(3)) {
            this->draw_string(61, 22, "[4] :", COLOR_PAIR_ID_WHITE);
            this->draw_string(67, 22, player_pokemon->get_move(3)->identifier.c_str(), COLOR_PAIR_ID_WHITE);
        }
    }
    else if (state == 0x20) {
        this->draw_string( 4, 22, "[1] : Potion",   player->get_potion_count()   > 0 ? COLOR_PAIR_ID_WHITE : COLOR_PAIR_ID_MID_GREY);
        this->draw_string(29, 22, "[2] : Revive",   player->get_revive_count()   > 0 ? COLOR_PAIR_ID_WHITE : COLOR_PAIR_ID_MID_GREY);
        this->draw_string(54, 22, "[3] : Pokeball", opponent->allow_capture() ? (player->get_pokeball_count() > 0 ? COLOR_PAIR_ID_WHITE : COLOR_PAIR_ID_MID_GREY) : COLOR_PAIR_ID_DARK_GREY);
        snprintf(buffer, sizeof (buffer), "(x%3d)", (int)player->get_potion_count());
        this->draw_string(19, 22, buffer, player->get_potion_count()   > 0 ? COLOR_PAIR_ID_WHITE : COLOR_PAIR_ID_MID_GREY);
        snprintf(buffer, sizeof (buffer), "(x%3d)", (int)player->get_revive_count());
        this->draw_string(44, 22, buffer, player->get_revive_count()   > 0 ? COLOR_PAIR_ID_WHITE : COLOR_PAIR_ID_MID_GREY);
        snprintf(buffer, sizeof (buffer), "(x%3d)", (int)player->get_pokeball_count());
        this->draw_string(69, 22, buffer, opponent->allow_capture() ? (player->get_pokeball_count() > 0 ? COLOR_PAIR_ID_WHITE : COLOR_PAIR_ID_MID_GREY) : COLOR_PAIR_ID_DARK_GREY);
    }
    else if (state == 0x2F) {
        std::string line;
        line += "You caught the wild " + opponent_pokemon->get_name() + "!";
        this->draw_string(40 - line.size() / 2, 22, line.c_str(), COLOR_PAIR_ID_WHITE);
    }
    else if (state == 0x2E) {
        std::string line;
        line += "The wild " + opponent_pokemon->get_name() + " got away...";
        this->draw_string(40 - line.size() / 2, 22, line.c_str(), COLOR_PAIR_ID_WHITE);
    }
    else if (state == 0x30) {
        this->draw_string(23, 22, "You Ran Away...       to Continue", COLOR_PAIR_ID_WHITE);
        this->draw_string(39, 22, "[esc]", COLOR_PAIR_ID_LIGHT_GREY);
    }
    else if (state == 0x16) {
        this->draw_string(20, 22, "Couldn't Get Away...       to Continue", COLOR_PAIR_ID_WHITE);
        this->draw_string(41, 22, "[esc]", COLOR_PAIR_ID_LIGHT_GREY);
    }
    else if (state == 0x40 || state == 0xF0 || state == 0x21 || state == 0x22) {
        Pokemon **list = player->get_pokemon();
        std::string line;
        int i;
        for (i = 0; i < 6; i++) {
            if (list[i])
               (((line += '[') += ('1' + i)) += ']') += list[i]->get_name().substr(0, 9) + " ";
        }
        this->draw_string(40 - line.size() / 2, 22, line.c_str(), COLOR_PAIR_ID_WHITE);
    }
    else if (state == 0xE8) {
        this->draw_string(26, 22, "You Win!       to Continue", COLOR_PAIR_ID_WHITE);
        this->draw_string(35, 22, "[esc]", COLOR_PAIR_ID_LIGHT_GREY);
    }
    else if (state == 0xEF) {
        this->draw_string(24, 22, "You Lose...       to Continue", COLOR_PAIR_ID_WHITE);
        this->draw_string(36, 22, "[esc]", COLOR_PAIR_ID_LIGHT_GREY);
    }
    else if ((state & 0xF0) == 0x50) { // attack result type
        // extract data
        int damage = state >> 11;
        bool crit = state & 0x200;
        bool miss = state & 0x100;
        int move_index = state & 0x03;
        bool player_attacking = !(state & 0x400);
        std::string line1, line2;
        line1 += (player_attacking ? player_pokemon->get_name() : opponent_pokemon->get_name()) + " used " +
            (player_attacking ? player_pokemon->get_move(move_index)->identifier : opponent_pokemon->get_move(move_index)->identifier) +
            " on " + (player_attacking ? opponent_pokemon->get_name() : player_pokemon->get_name()) + "!";
        if (miss) {
            line2 += "But it Missed!";
        }
        else {
            if (crit) {
                line2 += "It was a Critical Hit! ";
            }
            line2 += "It dealt ";
            snprintf(buffer, sizeof (buffer), "%d", damage);
            line2 += buffer;
            line2 += " damage!";
        }
        this->draw_string(40 - line1.size() / 2, 21, line1.c_str(), crit ? COLOR_PAIR_ID_YELLOW : COLOR_PAIR_ID_WHITE);
        this->draw_string(40 - line2.size() / 2, 22, line2.c_str(), crit ? COLOR_PAIR_ID_YELLOW : COLOR_PAIR_ID_WHITE);
    }

    // Draw player pokemon
    ColorPairID player_health_color = (
        (player_pokemon->get_health() > player_pokemon->get_hits() / 2) ?
        COLOR_PAIR_ID_DARK_GREEN :
        (player_pokemon->get_health() > player_pokemon->get_hits() / 5 ?
            COLOR_PAIR_ID_LIGHT_ORANGE :
            (player_pokemon->get_health() > 0 ? COLOR_PAIR_ID_LIGHT_RED : COLOR_PAIR_ID_MID_GREY)
        )
    );
    this->draw_string(2, 16, player_pokemon->get_name().c_str(), player_pokemon->is_male() ? COLOR_PAIR_ID_PINK : COLOR_PAIR_ID_BLUE);
    this->draw_string(2, 17, "HP", player_health_color);
    snprintf(buffer, sizeof (buffer), "%5d", player_pokemon->get_health());
    this->draw_string(5, 17, buffer, player_health_color);
    snprintf(buffer, sizeof (buffer), "%5d", player_pokemon->get_hits());
    this->draw_string(11, 17, buffer, player_health_color);
    this->draw_char(10, 17, '/', player_health_color);
    this->draw_char(17, 17, '[', player_health_color);
    this->draw_char(28, 17, ']', player_health_color);
    for (i = 0; i < 10; i++) {
        if (player_pokemon->get_health() >= player_pokemon->get_hits() / 10.f * (i + 1)) {
            this->draw_char(18 + i, 17, '#', player_health_color);
        }
        else {
            this->draw_char(18 + i, 17, '-', player_health_color);
        }
    }
    for (CSVDataTypes::TypeName type : Database::getInstance()->get_data_type_name()) {
        if ((std::uint32_t)type.type_id == player_pokemon->get_type_1() && type.local_language_id == 9) {
            this->draw_string(2, 18, type.name.c_str(), COLOR_PAIR_ID_LIGHT_GREY);
        }
        else if ((std::uint32_t)type.type_id == player_pokemon->get_type_2() && type.local_language_id == 9) {
            this->draw_string(15, 18, type.name.c_str(), COLOR_PAIR_ID_MID_GREY);
        }
    }
    this->draw_string(21, 16, "Lvl", COLOR_PAIR_ID_DARK_RED);
    snprintf(buffer, sizeof (buffer), "%3d", player_pokemon->get_level());
    this->draw_string(25, 16, buffer, COLOR_PAIR_ID_LIGHT_RED);
    Pokemon **p_list = player->get_pokemon();
    for (i = 0; i < 6; i++) {
        if (p_list[i]) {
            this->draw_char(3 + 2 * i, 19, ACS_DIAMOND, p_list[i] == player_pokemon ? COLOR_PAIR_ID_LIGHT_RED : (p_list[i]->get_health() > 0 ? COLOR_PAIR_ID_DARK_RED : COLOR_PAIR_ID_DARK_GREY));
        }
    }

    // Draw opponent pokemon
    ColorPairID opponent_health_color = (
        (opponent_pokemon->get_health() > opponent_pokemon->get_hits() / 2) ?
        COLOR_PAIR_ID_DARK_GREEN :
        (opponent_pokemon->get_health() > opponent_pokemon->get_hits() / 5 ?
            COLOR_PAIR_ID_LIGHT_ORANGE :
            (opponent_pokemon->get_health() > 0 ? COLOR_PAIR_ID_LIGHT_RED : COLOR_PAIR_ID_MID_GREY)
        )
    );
    this->draw_string(51, 2, opponent_pokemon->get_name().c_str(), opponent_pokemon->is_male() ? COLOR_PAIR_ID_PINK : COLOR_PAIR_ID_BLUE);
    this->draw_string(51, 3, "HP", opponent_health_color);
    snprintf(buffer, sizeof (buffer), "%5d", opponent_pokemon->get_health());
    this->draw_string(54, 3, buffer, opponent_health_color);
    snprintf(buffer, sizeof (buffer), "%5d", opponent_pokemon->get_hits());
    this->draw_string(60, 3, buffer, opponent_health_color);
    this->draw_char(59, 3, '/', opponent_health_color);
    this->draw_char(66, 3, '[', opponent_health_color);
    this->draw_char(77, 3, ']', opponent_health_color);
    for (i = 0; i < 10; i++) {
        if (opponent_pokemon->get_health() >= opponent_pokemon->get_hits() / 10.f * (i + 1)) {
            this->draw_char(67 + i, 3, '#', opponent_health_color);
        }
        else {
            this->draw_char(67 + i, 3, '-', opponent_health_color);
        }
    }
    for (CSVDataTypes::TypeName type : Database::getInstance()->get_data_type_name()) {
        if ((std::uint32_t)type.type_id == opponent_pokemon->get_type_1() && type.local_language_id == 9) {
            this->draw_string(51, 4, type.name.c_str(), COLOR_PAIR_ID_LIGHT_GREY);
        }
        else if ((std::uint32_t)type.type_id == opponent_pokemon->get_type_2() && type.local_language_id == 9) {
            this->draw_string(64, 4, type.name.c_str(), COLOR_PAIR_ID_MID_GREY);
        }
    }
    this->draw_string(70, 2, "Lvl", COLOR_PAIR_ID_DARK_RED);
    snprintf(buffer, sizeof (buffer), "%3d", opponent_pokemon->get_level());
    this->draw_string(74, 2, buffer, COLOR_PAIR_ID_LIGHT_RED);
    if (!opponent->allow_capture()) {
        p_list = opponent->get_pokemon();
        for (i = 0; i < 6; i++) {
            if (p_list[i]) {
                this->draw_char(52 + 2 * i, 5, ACS_DIAMOND, p_list[i] == opponent_pokemon ? COLOR_PAIR_ID_LIGHT_RED : (p_list[i]->get_health() > 0 ? COLOR_PAIR_ID_DARK_RED : COLOR_PAIR_ID_DARK_GREY));
            }
        }
    }
    else {
        this->draw_string(55, 5, "-- Wild --", COLOR_PAIR_ID_MID_GREY);
    }
}

void draw_pokemon_first_screen(Canvas *c, Pokemon *p, const char *n, int y) {
    char buffer[32];
    c->draw_string(y, 3, n, COLOR_PAIR_ID_LIGHT_VIOLET);
    c->draw_string(y-10 + (21 - p->get_name().size()) / 2, 4, p->get_name().c_str(), p->is_male() ? COLOR_PAIR_ID_PINK : COLOR_PAIR_ID_BLUE);
    c->draw_string(y-5, 8, "HP", COLOR_PAIR_ID_DARK_ORANGE);
    snprintf(buffer, sizeof (buffer), "%5d", p->get_hits());
    c->draw_string(y, 8, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
    c->draw_string(y-5, 9, "ATK", COLOR_PAIR_ID_DARK_ORANGE);
    snprintf(buffer, sizeof (buffer), "%5d", p->get_atk());
    c->draw_string(y, 9, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
    c->draw_string(y-5, 10, "SATK", COLOR_PAIR_ID_DARK_ORANGE);
    snprintf(buffer, sizeof (buffer), "%5d", p->get_satk());
    c->draw_string(y, 10, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
    c->draw_string(y-5, 11, "DEF", COLOR_PAIR_ID_DARK_ORANGE);
    snprintf(buffer, sizeof (buffer), "%5d", p->get_def());
    c->draw_string(y, 11, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
    c->draw_string(y-5, 12, "SDEF", COLOR_PAIR_ID_DARK_ORANGE);
    snprintf(buffer, sizeof (buffer), "%5d", p->get_sdef());
    c->draw_string(y, 12, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
    c->draw_string(y-5, 13, "SPD", COLOR_PAIR_ID_DARK_ORANGE);
    snprintf(buffer, sizeof (buffer), "%5d", p->get_spd());
    c->draw_string(y, 13, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
    for (CSVDataTypes::TypeName type : Database::getInstance()->get_data_type_name()) {
        if ((std::uint32_t)type.type_id == p->get_type_1() && type.local_language_id == 9) {
            c->draw_string(y-10 + (21 - type.name.size()) / 2, 5, type.name.c_str(), COLOR_PAIR_ID_WHITE);
        }
        else if ((std::uint32_t)type.type_id == p->get_type_2() && type.local_language_id == 9) {
            c->draw_string(y-10 + (21 - type.name.size()) / 2, 6, type.name.c_str(), COLOR_PAIR_ID_WHITE);
        }
    }
    if (p->get_move(0)) {
        c->draw_string(y-10 + (21 - p->get_move(0)->identifier.size()) / 2, 15, p->get_move(0)->identifier.c_str(), COLOR_PAIR_ID_LIGHT_RED);
    }
    if (p->get_move(1)) {
        c->draw_string(y-10 + (21 - p->get_move(1)->identifier.size()) / 2, 16, p->get_move(1)->identifier.c_str(), COLOR_PAIR_ID_LIGHT_RED);
    }
    if (p->get_move(2)) {
        c->draw_string(y-10 + (21 - p->get_move(2)->identifier.size()) / 2, 17, p->get_move(2)->identifier.c_str(), COLOR_PAIR_ID_LIGHT_RED);
    }
    if (p->get_move(3)) {
        c->draw_string(y-10 + (21 - p->get_move(3)->identifier.size()) / 2, 18, p->get_move(3)->identifier.c_str(), COLOR_PAIR_ID_LIGHT_RED);
    }
}

void Canvas::draw_screen_first_pokemon(Pokemon *op1, Pokemon *op2, Pokemon *op3) {
    this->draw_border();
    this->draw_string(31, 1, "Pick your Starter!", COLOR_PAIR_ID_WHITE);
    draw_pokemon_first_screen(this, op1, "1", 20);
    draw_pokemon_first_screen(this, op2, "2", 40);
    draw_pokemon_first_screen(this, op3, "3", 60);
}

void Canvas::screen_transition_spiral() {
    std::int8_t i, top, bottom, left, right;
    top = left = 0;
    bottom = 23;
    right = 79;
    while (top <= bottom && left <= right) {
        for (i = left; i <= right; i++) {
            this->draw_char(i, top, ' ', COLOR_PAIR_ID_BLACK);
            this->render();
            usleep(250);
        }
        top++;
        for (i = top; i <= bottom; i++) {
            this->draw_char(right, i, ' ', COLOR_PAIR_ID_BLACK);
            this->render();
            usleep(250);
        }
        right--;
        if (top <= bottom) {
            for (i = right; i >= left; i--) {
                this->draw_char(i, bottom, ' ', COLOR_PAIR_ID_BLACK);
                this->render();
                usleep(250);
            }
            bottom--;
        }
        if (left <= right) {
            for (i = bottom; i >= top; i--) {
                this->draw_char(left, i, ' ', COLOR_PAIR_ID_BLACK);
                this->render();
                usleep(250);
            }
            left++;
        }
    }
}
void Canvas::screen_transition_slide() {
    std::int8_t x, y;
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 80; x++) {
            this->draw_char(x, y, ' ', COLOR_PAIR_ID_BLACK);
            this->render();
        }
        usleep(12500);
    }
}