#ifndef _CANVAS_H
#define _CANVAS_H

#include <cstdint>
#include <ncurses.h>

#include "trainers.h"

class Canvas {
public:
    Canvas();
    ~Canvas();

    void draw_char(const unsigned int &x, const unsigned int &y, const chtype character, const ColorPairID color);
    void draw_string(const unsigned int &x, const unsigned int &y, const char *str, const ColorPairID color);
    void cls(const ColorPairID color);

    void flush();
    void render();

    void draw_screen_map(const TerrainMap &terrain, const TrainerMap& trainers, const char *debug_message, const int &world_x, const int &world_y);
    void draw_screen_trainer_list(const TrainerMap &trainers, const std::int16_t &scroll);
    void draw_screen_bag(TrainerPlayer *player, int selection);
    void draw_screen_center();
    void draw_screen_market();
    void draw_screen_battle(TrainerPlayer *player, Trainer *opponent, Pokemon *player_pokemon, Pokemon *opponent_pokemon, int state);
    void draw_screen_first_pokemon(Pokemon *op1, Pokemon *op2, Pokemon *op3);

    void screen_transition_spiral();
    void screen_transition_slide();

private:
    chtype viewport[24][80];
    ColorPairID colors[24][80];

    void draw_border();
};

#endif