#include "canvas.h"

#include <cstddef>
#include <cstring>
#include <cmath>
#include <ctime>
#include <unistd.h>
#include <cstdlib>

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
    this->dirty |= 1 << y;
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
        if ((this->dirty >> y) & 1) {
            for (x = 0; x < 80; x++) {
                mvaddch(y, x, (chtype)viewport[y][x] | COLOR_PAIR(colors[y][x]));
            }
        }
    }
    this->dirty = 0;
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
    this->draw_string(0, 23, p->get_name().c_str(), COLOR_PAIR_ID_BLUE);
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

void Canvas::draw_screen_center() {
    this->draw_border();
    this->draw_string(25, 1, "Welcome to the Pokemon Center!", COLOR_PAIR_ID_WHITE);
    this->draw_string(1, 22, "Press [<] to Leave.", COLOR_PAIR_ID_LIGHT_GREY);
}

void Canvas::draw_screen_market() {
    this->draw_border();
    this->draw_string(28, 1, "Welcome to the PokeMart!", COLOR_PAIR_ID_WHITE);
    this->draw_string(1, 22, "Press [<] to Leave.", COLOR_PAIR_ID_LIGHT_GREY);
}

void Canvas::draw_screen_battle(Trainer *opponent) {
    this->draw_string(1, 1, "Placeholder Screen for Battles...", COLOR_PAIR_ID_MID_GREY);
    this->draw_string(1, 2, "For now, just press [esc] to win the encounter.", COLOR_PAIR_ID_LIGHT_GREY);
    this->draw_string(1, 3, opponent->ENCOUNTER_TITLE, COLOR_PAIR_ID_LIGHT_VIOLET);

    Pokemon **ps = opponent->get_pokemon();
    int i;
    char buffer[32];
    for (i = 0; i < 6; i++) {
        if (ps[i]) {
            this->draw_string(2, 4 + i * 3, ps[i]->get_name().c_str(), COLOR_PAIR_ID_BLUE);
            this->draw_string(5, 5 + i * 3, "HP", COLOR_PAIR_ID_DARK_ORANGE);
            snprintf(buffer, sizeof (buffer), "%5d", ps[i]->get_hits());
            this->draw_string(8, 5 + i * 3, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
            this->draw_string(14, 5 + i * 3, "ATK", COLOR_PAIR_ID_DARK_ORANGE);
            snprintf(buffer, sizeof (buffer), "%5d", ps[i]->get_atk());
            this->draw_string(18, 5 + i * 3, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
            this->draw_string(24, 5 + i * 3, "SATK", COLOR_PAIR_ID_DARK_ORANGE);
            snprintf(buffer, sizeof (buffer), "%5d", ps[i]->get_satk());
            this->draw_string(29, 5 + i * 3, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
            this->draw_string(35, 5 + i * 3, "DEF", COLOR_PAIR_ID_DARK_ORANGE);
            snprintf(buffer, sizeof (buffer), "%5d", ps[i]->get_def());
            this->draw_string(39, 5 + i * 3, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
            this->draw_string(45, 5 + i * 3, "SDEF", COLOR_PAIR_ID_DARK_ORANGE);
            snprintf(buffer, sizeof (buffer), "%5d", ps[i]->get_sdef());
            this->draw_string(50, 5 + i * 3, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
            this->draw_string(56, 5 + i * 3, "SPD", COLOR_PAIR_ID_DARK_ORANGE);
            snprintf(buffer, sizeof (buffer), "%5d", ps[i]->get_spd());
            this->draw_string(60, 5 + i * 3, buffer, COLOR_PAIR_ID_LIGHT_ORANGE);
            for (CSVDataTypes::TypeName type : Database::getInstance()->get_data_type_name()) {
                if ((std::uint32_t)type.type_id == ps[i]->get_type_1() && type.local_language_id == 9) {
                    this->draw_string(30, 4 + i * 3, type.name.c_str(), COLOR_PAIR_ID_WHITE);
                }
                else if ((std::uint32_t)type.type_id == ps[i]->get_type_2() && type.local_language_id == 9) {
                    this->draw_string(40, 4 + i * 3, type.name.c_str(), COLOR_PAIR_ID_WHITE);
                }
            }
            this->draw_string(20, 4 + i * 3, "LVL", COLOR_PAIR_ID_DARK_RED);
            snprintf(buffer, sizeof (buffer), "%3d", ps[i]->get_level());
            this->draw_string(24, 4 + i * 3, buffer, COLOR_PAIR_ID_LIGHT_RED);

            if (ps[i]->get_move(0))
                this->draw_string(3, 6 + i * 3, ps[i]->get_move(0)->identifier.c_str(), COLOR_PAIR_ID_LIGHT_RED);
            if (ps[i]->get_move(1))
                this->draw_string(23, 6 + i * 3, ps[i]->get_move(1)->identifier.c_str(), COLOR_PAIR_ID_LIGHT_RED);
            if (ps[i]->get_move(2))
                this->draw_string(43, 6 + i * 3, ps[i]->get_move(2)->identifier.c_str(), COLOR_PAIR_ID_LIGHT_RED);
            if (ps[i]->get_move(3))
                this->draw_string(63, 6 + i * 3, ps[i]->get_move(3)->identifier.c_str(), COLOR_PAIR_ID_LIGHT_RED);
        }
    }
}

void Canvas::draw_screen_first_pokemon(Pokemon *op1, Pokemon *op2, Pokemon *op3) {
    this->draw_border();
    this->draw_string(31, 1, "Pick your Starter!", COLOR_PAIR_ID_WHITE);

    this->draw_string(20, 3, "1", COLOR_PAIR_ID_LIGHT_VIOLET);
    this->draw_string(10 + (21 - op1->get_name().size()) / 2, 4, op1->get_name().c_str(), COLOR_PAIR_ID_BLUE);
    this->draw_string(40, 3, "2", COLOR_PAIR_ID_LIGHT_VIOLET);
    this->draw_string(30 + (21 - op2->get_name().size()) / 2, 4, op2->get_name().c_str(), COLOR_PAIR_ID_BLUE);
    this->draw_string(60, 3, "3", COLOR_PAIR_ID_LIGHT_VIOLET);
    this->draw_string(50 + (21 - op3->get_name().size()) / 2, 4, op3->get_name().c_str(), COLOR_PAIR_ID_BLUE);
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