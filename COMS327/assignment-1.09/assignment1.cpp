#include "world_map.h"
#include "canvas.h"
#include "csv.h"

#include <cstdlib>
#include <cstring>
#include <ctime>

#include <string>

// global references
static Canvas *r_canvas;
static WorldMap *r_world;
static TerrainMap *r_terrain_map;
static TrainerMap *r_trainer_map;
static heap_t *r_turn_queue;
static Trainer *r_opponent;
static WildEncounter *r_wild_encounter;
static GameState *r_game_state;
static bool *r_flag_has_quit;
static std::int16_t *r_scroll_trainer_list;
static const char *r_map_debug_message;
static int *r_bag_selection;

void change_game_state(const GameState &new_state) {
    if (!(new_state == GAME_STATE_TRAINER_LIST || *r_game_state == GAME_STATE_TRAINER_LIST || new_state == GAME_STATE_BAG || *r_game_state == GAME_STATE_BAG)) {
        if (new_state == GAME_STATE_BATTLE || *r_game_state == GAME_STATE_BATTLE) {
            r_canvas->screen_transition_spiral();
        }
        else {
            r_canvas->screen_transition_slide();
        }
    }
    else {
        *r_scroll_trainer_list = 0;
    }
    *r_game_state = new_state;
}

void start_battle(Trainer *with) {
    r_opponent = with;
    change_game_state(GAME_STATE_BATTLE);
}

int get_input() {
    int input;
    input = getch();
    if (input == 'q') {
        *r_flag_has_quit = true;
    }
    return input;
}

void change_overworld_map(const std::int8_t &direction) {
    std::int16_t x, y, in_pos;
    x = r_world->get_x();
    y = r_world->get_y();
    in_pos = -1;
    switch (direction) {
    case 0:
        x--;
        in_pos = r_terrain_map->get_west_gate() + 78;
        break;
    case 1:
        x++;
        in_pos = r_terrain_map->get_east_gate() - 78;
        break;
    case 2:
        y--;
        in_pos = r_terrain_map->get_north_gate() + 1520;
        break;
    case 3:
        y++;
        in_pos = r_terrain_map->get_south_gate() - 1520;
        break;
    }
    if (in_pos == -1) {
        *r_flag_has_quit = true; // soft crash game
        return;
    }
    if (r_world->get_board(x, y, &r_terrain_map, &r_trainer_map)) {
        *r_flag_has_quit = true; // soft crash game
        return;
    }
    if (r_trainer_map->move_trainer(r_world->get_pc()->get_position(), in_pos)) {
        r_trainer_map->swap_trainers(r_world->get_pc()->get_position(), in_pos);
    }
    r_world->set_position(x, y);
    r_turn_queue = &(r_trainer_map->get_turn_queue());
    r_world->recalculate_cost_maps();
}

void set_overworld_map(const std::int16_t &x, const std::int16_t &y) {
    if (r_world->get_board(x, y, &r_terrain_map, &r_trainer_map)) {
        *r_flag_has_quit = true; // soft crash game
        return;
    }
    r_world->set_position(x, y);
    r_turn_queue = &(r_trainer_map->get_turn_queue());
    r_world->recalculate_cost_maps();
}

#define PLAYER_MOVE(offset) { \
    if (!r_trainer_map->get_trainer_at(pos + (offset))) { \
        move_to = pos + (offset); \
    } \
    else { \
        collision = r_trainer_map->get_trainer_at(pos + (offset)); \
        if (collision->is_defeated()) { \
            r_map_debug_message = collision->DEFEATED_MESSAGE; \
            return 0; \
        } \
        else { \
            start_battle(collision); \
            return 0; \
        } \
    } \
}
int get_fly_coordinate() {
    int fly_input;
    std::string fly_raw_string = "";
    move(0, 35);
    fly_raw_string.clear();
    while ((fly_input = getch())) {
        if (((fly_input >= '0' && fly_input <= '9') || fly_input == '-')) {
            fly_raw_string.push_back(fly_input);
            addch(fly_input | COLOR_PAIR(COLOR_PAIR_ID_WHITE));
        }
        else if (fly_input == KEY_BACKSPACE || fly_input == 127) {
            if (!fly_raw_string.empty()) {
                fly_raw_string.pop_back();
                mvaddch(0, 35 + fly_raw_string.size(), ' ' | COLOR_PAIR(COLOR_PAIR_ID_BLACK));
                move(0, 35 + fly_raw_string.size());
            }
        }
        else if (fly_input == '\n' || fly_input == '\r') {
            break;
        }
    }
    if (fly_raw_string.empty()) {
        return 0;
    }
    try {
        return std::stoi(fly_raw_string);
    }
    catch (...) {}
    return 0;
}
std::int32_t process_player_overworld() {
    int input;
    std::int16_t pos, move_to;
    std::int32_t x;
    Trainer *collision;

    int fly_x, fly_y;
    static std::string fly_message;

    input = get_input();
    pos = r_world->get_pc()->get_position();
    move_to = -1;
    fly_x = fly_y = 0;

    r_map_debug_message = "";

    switch(input) {
    case '7':
    case 'y':
        PLAYER_MOVE(-81);
        break;
    case '8':
    case 'k':
    case 'w':
    case KEY_UP:
        PLAYER_MOVE(-80);
        break;
    case '9':
    case 'u':
        PLAYER_MOVE(-79);
        break;
    case '6':
    case 'l':
    case 'd':
    case KEY_RIGHT:
        PLAYER_MOVE(1);
        break;
    case '3':
    case 'n':
        PLAYER_MOVE(81);
        break;
    case '2':
    case 'j':
    case 's':
    case KEY_DOWN:
        PLAYER_MOVE(80);
        break;
    case '1':
    case 'b':
        PLAYER_MOVE(79);
        break;
    case '4':
    case 'h':
    case 'a':
    case KEY_LEFT:
        PLAYER_MOVE(-1);
        break;
    case '5':
    case ' ':
    case '.':
        return 10;
    case '>':
        if (r_terrain_map->get_tile_at(pos) == TILE_TYPE_CENTER) {
            change_game_state(GAME_STATE_CENTER);
            return 0;
        }
        else if (r_terrain_map->get_tile_at(pos) == TILE_TYPE_MARKET) {
            change_game_state(GAME_STATE_MARKET);
            return 0;
        }
        else {
            r_map_debug_message = "The command [>] cannot be performed right now...";
            return 0;
        }
        break;
    case 't':
        change_game_state(GAME_STATE_TRAINER_LIST);
        return 0;
    case 'B':
        change_game_state(GAME_STATE_BAG);
        return 0;
    case 'f':
        r_canvas->draw_screen_map(*r_terrain_map, *r_trainer_map, "[Fly Command] Insert X-Coordinate:", r_world->get_x(), r_world->get_y());
        r_canvas->render();
        fly_x = get_fly_coordinate();
        r_canvas->draw_screen_map(*r_terrain_map, *r_trainer_map, "[Fly Command] Insert Y-Coordinate:", r_world->get_x(), r_world->get_y());
        r_canvas->render();
        fly_y = get_fly_coordinate();
        if (fly_x < -200) { fly_x = -200; }
        if (fly_x > 200) { fly_x = 200; }
        if (fly_y < -200) { fly_y = -200; }
        if (fly_y > 200) { fly_y = 200; }
        fly_message = ("Flew to " + std::to_string(abs(fly_y)) + (fly_y <= 0 ? " North by " : " South by ") + std::to_string(abs(fly_x)) + (fly_x >= 0 ? " East." : " West."));
        r_map_debug_message = fly_message.c_str();
        set_overworld_map(fly_x + 200, fly_y + 200);
        return 0;
    default:
        r_map_debug_message = "Unknown command.";
        return 0;
    }
    if ((x = r_trainer_map->get_tile_cost(TRAVEL_TYPE_PC, r_terrain_map->get_tile_at(move_to))) < infty) {
        if (r_terrain_map->get_tile_at(move_to) == TILE_TYPE_GATE) {
            change_overworld_map((move_to % 80 == 0) ? 0 : ((move_to % 80 == 79) ? 1 : ((move_to / 80 == 0) ? 2 : 3)));
            return 0;
        }
        r_trainer_map->move_trainer(pos, move_to);
        r_world->recalculate_cost_maps();
        if (r_terrain_map->get_tile_at(move_to) == TILE_TYPE_GRASS &&  rand() % 100 < 10) {
            try {
                r_wild_encounter->give_random_pokemon(r_world->get_x(), r_world->get_y(), true);
            }
            catch (int err) {
                *r_flag_has_quit = true;
            }
            start_battle(r_wild_encounter);
        }
        return x;
    }
    r_map_debug_message = "The path is blocked... Maybe there's another way?";
    return 0;
}

void process_screen_map() {
    heap_t *heap;
    TurnOrderNode *actor;
    std::int32_t x;

    heap = &*r_turn_queue;
    actor = static_cast<TurnOrderNode *>(heap_remove_min(heap));
    actor->hn = NULL;

    if (actor->trainer) {
        switch (actor->trainer->get_type()) {
        case TRAINER_TYPE_PLAYER:
            x = process_player_overworld();
            if (*r_flag_has_quit) {
                return;
            }
            break;
        case TRAINER_TYPE_HIKER:
            x = actor->trainer->ai(*r_terrain_map, *r_trainer_map, r_world->get_cost_map(true));
            break;
        case TRAINER_TYPE_RIVAL:
            x = actor->trainer->ai(*r_terrain_map, *r_trainer_map, r_world->get_cost_map(false));
            break;
        default:
            x = actor->trainer->ai(*r_terrain_map, *r_trainer_map, nullptr);
        }
        if (x < 0) {
            x = 0;
            start_battle(actor->trainer);
        }

        actor->time += x;
        actor->hn = heap_insert(heap, actor);
    }
    else {
        actor->time += 127;
        actor->hn = heap_insert(heap, actor);
    }
}

void process_screen_trainer_list() {
    int input;
    input = get_input();
    if (input == KEY_UP) {
        if (*r_scroll_trainer_list > 0) {
            (*r_scroll_trainer_list)--;
        }
    }
    else if (input == KEY_DOWN) {
        if (*r_scroll_trainer_list + 10 < r_trainer_map->get_number_of_trainers()) {
            (*r_scroll_trainer_list)++;
        }
    }
    else if (input == 27) { // escape
        change_game_state(GAME_STATE_MAP);
    }
}
void process_screen_center() {
    int input;
    int i;
    Pokemon **list = r_world->get_pc()->get_pokemon();
    input = get_input();
    for (i = 0; i < 6; i++) {
        if (list[i]) {
            list[i]->heal(list[i]->get_hits()); // full heal
        }
    }
    if (input == '<') {
        change_game_state(GAME_STATE_MAP);
    }
}
void process_screen_market() {
    int input;
    input = get_input();
    r_world->get_pc()->visit_store();
    if (input == '<') {
        change_game_state(GAME_STATE_MAP);
    }
}
void process_screen_bag() {
    int input;
    Trainer *pc;
    input = get_input();
    pc = r_world->get_pc();
    if (*r_bag_selection < 0 || *r_bag_selection >= 3) {
        if (input == '1' || input == '2') {
            *r_bag_selection = input - '1';
        }
        else if (input == 27) {
            *r_bag_selection = -1;
            change_game_state(GAME_STATE_MAP);
        }
    }
    else {
        if (input == 27) {
            *r_bag_selection = -1;
        }
        else {
            switch (*r_bag_selection) {
            case 0:
                if (input == '1' && pc->get_pokemon()[0]) {
                    pc->use_potion(0);
                }
                else if (input == '2' && pc->get_pokemon()[1]) {
                    pc->use_potion(1);
                }
                else if (input == '3' && pc->get_pokemon()[2]) {
                    pc->use_potion(2);
                }
                else if (input == '4' && pc->get_pokemon()[3]) {
                    pc->use_potion(3);
                }
                else if (input == '5' && pc->get_pokemon()[4]) {
                    pc->use_potion(4);
                }
                else if (input == '6' && pc->get_pokemon()[5]) {
                    pc->use_potion(5);
                }
                break;
            case 1:
                if (input == '1' && pc->get_pokemon()[0]) {
                    pc->use_revive(0);
                }
                else if (input == '2' && pc->get_pokemon()[1]) {
                    pc->use_revive(1);
                }
                else if (input == '3' && pc->get_pokemon()[2]) {
                    pc->use_revive(2);
                }
                else if (input == '4' && pc->get_pokemon()[3]) {
                    pc->use_revive(3);
                }
                else if (input == '5' && pc->get_pokemon()[4]) {
                    pc->use_revive(4);
                }
                else if (input == '6' && pc->get_pokemon()[5]) {
                    pc->use_revive(5);
                }
                break;
            }
        }
    }
}
void process_screen_battle() {
    static int menu_state = 0x00;
    static int active_player = 0;
    static int active_opponent = 0;
    int input;
    input = get_input();
    TrainerPlayer *player = (TrainerPlayer *)r_world->get_pc();

    if (menu_state == 0x00 && player->get_pokemon()[active_player]->get_health() <= 0) {
        int i;
        for (i = 0; i < 6; i++) {
            if (player->get_pokemon()[(active_player + i) % 6] && player->get_pokemon()[(active_player + i) % 6]->get_health() > 0) {
                active_player = (active_player + i) % 6;
                break;
            }
        }
    }

    r_canvas->draw_screen_battle(
        player,
        const_cast<Trainer *>(r_opponent),
        player->get_pokemon()[active_player],
        r_opponent->get_pokemon()[active_opponent],
        menu_state
    );
    r_canvas->render();

    if (!r_opponent->has_living_pokemon()) {
        menu_state = 0xE8;
        do {
            r_canvas->draw_screen_battle(
                player,
                const_cast<Trainer *>(r_opponent),
                player->get_pokemon()[active_player],
                r_opponent->get_pokemon()[active_opponent],
                menu_state
            );
            r_canvas->render();
        } while ((input = get_input()) != 27);
        menu_state = 0x00;
        active_player = 0;
        active_opponent = 0;
        r_opponent->defeat();
        change_game_state(GAME_STATE_MAP);
        return;
    }
    else if (!player->has_living_pokemon()) {
        menu_state = 0xEF;
        do {
            r_canvas->draw_screen_battle(
                player,
                const_cast<Trainer *>(r_opponent),
                player->get_pokemon()[active_player],
                r_opponent->get_pokemon()[active_opponent],
                menu_state
            );
            r_canvas->render();
        } while ((input = get_input()) != 27);
        menu_state = 0x00;
        active_player = 0;
        active_opponent = 0;
        r_opponent->defeat();
        change_game_state(GAME_STATE_MAP);
        return;
    }
    else {
        // main
        r_canvas->draw_screen_battle(
            player,
            const_cast<Trainer *>(r_opponent),
            player->get_pokemon()[active_player],
            r_opponent->get_pokemon()[active_opponent],
            menu_state
        );
        r_canvas->render();
        switch (menu_state) {
            case 0x00:
                if (input == '1') {
                    menu_state = 0x10;
                }
                else if (input == '2') {
                    menu_state = 0x20;
                }
                else if (input == '3') {
                    if (r_opponent->allow_flee()) {
                        if ((rand() & 0xFF) <= 127) { // 50% run chance
                            menu_state = 0x30;
                            do {
                                r_canvas->draw_screen_battle(
                                    player,
                                    const_cast<Trainer *>(r_opponent),
                                    player->get_pokemon()[active_player],
                                    r_opponent->get_pokemon()[active_opponent],
                                    menu_state
                                );
                                r_canvas->render();
                            } while ((input = get_input()) != 27);
                            menu_state = 0x00;
                            active_player = 0;
                            active_opponent = 0;
                            r_opponent->defeat();
                            change_game_state(GAME_STATE_MAP);
                            return;
                        }
                        else {
                            menu_state = 0x16;
                            do {
                                r_canvas->draw_screen_battle(
                                    player,
                                    const_cast<Trainer *>(r_opponent),
                                    player->get_pokemon()[active_player],
                                    r_opponent->get_pokemon()[active_opponent],
                                    menu_state
                                );
                                r_canvas->render();
                            } while ((input = get_input()) != 27);
                        }
                    }
                }
                else if (input == '4') {
                    menu_state = 0x40;
                }
                break;
            case 0x10:
            {
                Pokemon *r_poke = player->get_pokemon()[active_player];
                if (input == 27) {
                    menu_state = 0x00;
                }
                else if (input == '1' && r_poke->get_move(0)) {
                    menu_state = 0x11;
                }
                else if (input == '2' && r_poke->get_move(1)) {
                    menu_state = 0x12;
                }
                else if (input == '3' && r_poke->get_move(2)) {
                    menu_state = 0x13;
                }
                else if (input == '4' && r_poke->get_move(3)) {
                    menu_state = 0x14;
                }
                break;
            }
            case 0x20:
                if (input == 27) {
                    menu_state = 0x00;
                }
                else if (input == '1' && player->get_potion_count() > 0) {
                    menu_state = 0x21;
                }
                else if (input == '2' && player->get_revive_count() > 0) {
                    menu_state = 0x22;
                }
                else if (input == '3' && player->get_pokeball_count() > 0) {
                    menu_state = 0x23;
                }
                break;
            case 0x40:
                if (input == 27) {
                    menu_state = 0x00;
                    break;
                }
            case 0xF0:
                if (input == '1' && player->get_pokemon()[0] && player->get_pokemon()[0]->get_health() > 0) {
                    active_player = 0;
                    menu_state = menu_state == 0xF0 ? 0x00 : 0x15;
                }
                else if (input == '2' && player->get_pokemon()[1] && player->get_pokemon()[1]->get_health() > 0) {
                    active_player = 1;
                    menu_state = menu_state == 0xF0 ? 0x00 : 0x15;
                }
                else if (input == '3' && player->get_pokemon()[2] && player->get_pokemon()[2]->get_health() > 0) {
                    active_player = 2;
                    menu_state = menu_state == 0xF0 ? 0x00 : 0x15;
                }
                else if (input == '4' && player->get_pokemon()[3] && player->get_pokemon()[3]->get_health() > 0) {
                    active_player = 3;
                    menu_state = menu_state == 0xF0 ? 0x00 : 0x15;
                }
                else if (input == '5' && player->get_pokemon()[4] && player->get_pokemon()[4]->get_health() > 0) {
                    active_player = 4;
                    menu_state = menu_state == 0xF0 ? 0x00 : 0x15;
                }
                else if (input == '6' && player->get_pokemon()[5] && player->get_pokemon()[5]->get_health() > 0) {
                    active_player = 5;
                    menu_state = menu_state == 0xF0 ? 0x00 : 0x15;
                }
                break;
            case 0x21:
            case 0x22:
                if (input == 27) {
                    menu_state = 0x20;
                }
                else if (input == '1' && player->get_pokemon()[0]) {
                    if (menu_state == 0x21 ? player->use_potion(0) : player->use_revive(0)) {
                        menu_state = 0x15;
                    }
                }
                else if (input == '2' && player->get_pokemon()[1]) {
                    if (menu_state == 0x21 ? player->use_potion(1) : player->use_revive(1)) {
                        menu_state = 0x15;
                    }
                }
                else if (input == '3' && player->get_pokemon()[2]) {
                    if (menu_state == 0x21 ? player->use_potion(2) : player->use_revive(2)) {
                        menu_state = 0x15;
                    }
                }
                else if (input == '4' && player->get_pokemon()[3]) {
                    if (menu_state == 0x21 ? player->use_potion(3) : player->use_revive(3)) {
                        menu_state = 0x15;
                    }
                }
                else if (input == '5' && player->get_pokemon()[4]) {
                    if (menu_state == 0x21 ? player->use_potion(4) : player->use_revive(4)) {
                        menu_state = 0x15;
                    }
                }
                else if (input == '6' && player->get_pokemon()[5]) {
                    if (menu_state == 0x21 ? player->use_potion(5) : player->use_revive(5)) {
                        menu_state = 0x15;
                    }
                }
                break;
            case 0x23:
                if (player->use_pokeball(r_opponent, r_opponent->get_pokemon()[active_opponent])) {
                    menu_state = 0x2F;
                    do {
                        r_canvas->draw_screen_battle(
                            player,
                            const_cast<Trainer *>(r_opponent),
                            player->get_pokemon()[active_player],
                            r_opponent->get_pokemon()[active_opponent],
                            menu_state
                        );
                        r_canvas->render();
                    } while ((input = get_input()) != 27);
                    menu_state = 0x00;
                    active_player = 0;
                    active_opponent = 0;
                    r_opponent->defeat();
                    change_game_state(GAME_STATE_MAP);
                    return;
                }
                else if (r_opponent->allow_capture()) {
                    menu_state = 0x2E;
                    do {
                        r_canvas->draw_screen_battle(
                            player,
                            const_cast<Trainer *>(r_opponent),
                            player->get_pokemon()[active_player],
                            r_opponent->get_pokemon()[active_opponent],
                            menu_state
                        );
                        r_canvas->render();
                    } while ((input = get_input()) != 27);
                    menu_state = 0x00;
                    active_player = 0;
                    active_opponent = 0;
                    r_opponent->defeat();
                    change_game_state(GAME_STATE_MAP);
                    return;
                }
                break;
            case 0x11:
            case 0x12:
            case 0x13:
            case 0x14:
            case 0x15:
            case 0x16:
            {
                const CSVDataTypes::Move *player_opt = nullptr, *opponent_opt = nullptr;
                int plr_move;
                int op_i, op_m;
                if (menu_state - 0x11 >= 0 && menu_state - 0x11 < 4) {
                    player_opt = player->get_pokemon()[active_player]->get_move(menu_state - 0x11);
                    plr_move = menu_state - 0x11;
                }
                else {
                    plr_move = -1;
                }
                op_m = rand() & 0x3;
                for (op_i = 0; op_i < 4; op_i++) {
                    if (r_opponent->get_pokemon()[active_opponent]->get_move((op_i + op_m) & 0x3)) {
                        opponent_opt = r_opponent->get_pokemon()[active_opponent]->get_move((op_i + op_m) & 0x3);
                        break;
                    }
                }
                if (player_opt) {
                    if (player_opt->priority > opponent_opt->priority ||
                        (player_opt->priority == opponent_opt->priority &&
                            (player->get_pokemon()[active_player]->get_spd() > r_opponent->get_pokemon()[active_opponent]->get_spd() ||
                                (player->get_pokemon()[active_player]->get_spd() == r_opponent->get_pokemon()[active_opponent]->get_spd() && (rand() & 1))
                            )
                        )
                    ) {
                        // player
                        CombatResult res = player->get_pokemon()[active_player]->attack(*r_opponent->get_pokemon()[active_opponent], player_opt);
                        menu_state = 0x50 + (plr_move);
                        menu_state |= ((int)res.damage << 11) | (res.miss ? 0x100 : 0) | (res.critical_hit ? 0x200 : 0);
                        do {
                            r_canvas->draw_screen_battle(
                                player,
                                const_cast<Trainer *>(r_opponent),
                                player->get_pokemon()[active_player],
                                r_opponent->get_pokemon()[active_opponent],
                                menu_state
                            );
                            r_canvas->render();
                        } while ((input = get_input()) != 27);
                        if (r_opponent->get_pokemon()[active_opponent]->get_health() > 0) {
                            // opponent
                            res = r_opponent->get_pokemon()[active_opponent]->attack(*player->get_pokemon()[active_player], opponent_opt);
                            menu_state = 0x50 + ((op_i + op_m) & 0x3);
                            menu_state |= ((int)res.damage << 11) | (res.miss ? 0x100 : 0) | (res.critical_hit ? 0x200 : 0) | 0x400;
                            do {
                                r_canvas->draw_screen_battle(
                                    player,
                                    const_cast<Trainer *>(r_opponent),
                                    player->get_pokemon()[active_player],
                                    r_opponent->get_pokemon()[active_opponent],
                                    menu_state
                                );
                                r_canvas->render();
                            } while ((input = get_input()) != 27);
                            if (player->get_pokemon()[active_player]->get_health() <= 0) {
                                menu_state = 0xF0;
                            }
                        }
                        else if (r_opponent->has_living_pokemon()) {
                            // this will truncate, since we know that there is a living pokemon in the list
                            while (!r_opponent->get_pokemon()[active_opponent] || r_opponent->get_pokemon()[active_opponent]->get_health() <= 0) {
                                active_opponent++;
                            }
                        }
                    }
                    else {
                        // opponent
                        CombatResult res = r_opponent->get_pokemon()[active_opponent]->attack(*player->get_pokemon()[active_player], opponent_opt);
                        menu_state = 0x50 + ((op_i + op_m) & 0x3);
                        menu_state |= ((int)res.damage << 11) | (res.miss ? 0x100 : 0) | (res.critical_hit ? 0x200 : 0) | 0x400;
                        do {
                            r_canvas->draw_screen_battle(
                                player,
                                const_cast<Trainer *>(r_opponent),
                                player->get_pokemon()[active_player],
                                r_opponent->get_pokemon()[active_opponent],
                                menu_state
                            );
                            r_canvas->render();
                        } while ((input = get_input()) != 27);
                        if (player->get_pokemon()[active_player]->get_health() > 0) {
                            // player
                            res = player->get_pokemon()[active_player]->attack(*r_opponent->get_pokemon()[active_opponent], player_opt);
                            menu_state = 0x50 + (plr_move);
                            menu_state |= ((int)res.damage << 11) | (res.miss ? 0x100 : 0) | (res.critical_hit ? 0x200 : 0);
                            do {
                                r_canvas->draw_screen_battle(
                                    player,
                                    const_cast<Trainer *>(r_opponent),
                                    player->get_pokemon()[active_player],
                                    r_opponent->get_pokemon()[active_opponent],
                                    menu_state
                                );
                                r_canvas->render();
                            } while ((input = get_input()) != 27);
                            if (r_opponent->get_pokemon()[active_opponent]->get_health() <= 0 && r_opponent->has_living_pokemon()) {
                                // this will truncate, since we know that there is a living pokemon in the list
                                while (!r_opponent->get_pokemon()[active_opponent] || r_opponent->get_pokemon()[active_opponent]->get_health() <= 0) {
                                    active_opponent++;
                                }
                            }
                        }
                        else {
                            menu_state = 0xF0;
                        }
                    }
                }
                else {
                    // opponent
                    CombatResult res = r_opponent->get_pokemon()[active_opponent]->attack(*player->get_pokemon()[active_player], opponent_opt);
                    menu_state = 0x50 + ((op_i + op_m) & 0x3);
                    menu_state |= ((int)res.damage << 11) | (res.miss ? 0x100 : 0) | (res.critical_hit ? 0x200 : 0) | 0x400;
                    do {
                        r_canvas->draw_screen_battle(
                            player,
                            const_cast<Trainer *>(r_opponent),
                            player->get_pokemon()[active_player],
                            r_opponent->get_pokemon()[active_opponent],
                            menu_state
                        );
                        r_canvas->render();
                    } while ((input = get_input()) != 27);
                    if (player->get_pokemon()[active_player]->get_health() <= 0) {
                        menu_state = 0xF0;
                    }
                }
                if (!r_opponent->has_living_pokemon()) {
                    menu_state = 0xE8;
                    do {
                        r_canvas->draw_screen_battle(
                            player,
                            const_cast<Trainer *>(r_opponent),
                            player->get_pokemon()[active_player],
                            r_opponent->get_pokemon()[active_opponent],
                            menu_state
                        );
                        r_canvas->render();
                    } while ((input = get_input()) != 27);
                    menu_state = 0x00;
                    active_player = 0;
                    active_opponent = 0;
                    r_opponent->defeat();
                    change_game_state(GAME_STATE_MAP);
                    return;
                }
                else if (!player->has_living_pokemon()) {
                    menu_state = 0xEF;
                    do {
                        r_canvas->draw_screen_battle(
                            player,
                            const_cast<Trainer *>(r_opponent),
                            player->get_pokemon()[active_player],
                            r_opponent->get_pokemon()[active_opponent],
                            menu_state
                        );
                        r_canvas->render();
                    } while ((input = get_input()) != 27);
                    menu_state = 0x00;
                    active_player = 0;
                    active_opponent = 0;
                    r_opponent->defeat();
                    change_game_state(GAME_STATE_MAP);
                    return;
                }
                else if (menu_state != 0xF0) {
                    menu_state = 0x00;
                }
                break;
            }
        }
        r_canvas->draw_screen_battle(
            player,
            const_cast<Trainer *>(r_opponent),
            player->get_pokemon()[active_player],
            r_opponent->get_pokemon()[active_opponent],
            menu_state
        );
        r_canvas->render();
    }
}

void process_first_pokemon() {
    int in = 0;
    std::int32_t num_pokemon = 0;
    for (CSVDataTypes::Pokemon p : Database::getInstance()->get_data_pokemon()) {
        // only allow default pokemon to be selected
        if (p.is_default) num_pokemon++;
    }
    Pokemon *op1 = new Pokemon(rand() % num_pokemon, 1);
    Pokemon *op2 = new Pokemon(rand() % num_pokemon, 1);
    Pokemon *op3 = new Pokemon(rand() % num_pokemon, 1);
    while (!(*r_flag_has_quit)) {
        r_canvas->draw_screen_first_pokemon(op1, op2, op3);
        r_canvas->render();
        in = get_input();
        if (in == '1') {
            r_world->get_pc()->give_pokemon(op1);
            delete op2;
            delete op3;
            change_game_state(GAME_STATE_MAP);
            break;
        }
        else if (in == '2') {
            r_world->get_pc()->give_pokemon(op2);
            delete op1;
            delete op3;
            change_game_state(GAME_STATE_MAP);
            break;
        }
        if (in == '3') {
            r_world->get_pc()->give_pokemon(op3);
            delete op1;
            delete op2;
            change_game_state(GAME_STATE_MAP);
            break;
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc == 2) {
        if (Database::getInstance()->read(argv[1])) {
            Database::end();
            return 0;
        }
    }
    Database::getInstance()->load();
    srand(time(NULL));

    Canvas canvas;
    WorldMap world;
    GameState game_state = GAME_STATE_FIRST_POKEMON;
    bool flag_has_quit = false;
    std::int16_t scroll_trainer_list = 0;
    WildEncounter wild_encounter;
    int bag_selection = -1;

    r_canvas = &canvas;
    r_world = &world;
    r_game_state = &game_state;
    r_flag_has_quit = &flag_has_quit;
    r_scroll_trainer_list = &scroll_trainer_list;
    r_terrain_map = nullptr;
    r_trainer_map = nullptr;
    r_turn_queue = nullptr;
    r_opponent = nullptr;
    r_wild_encounter = &wild_encounter;
    r_map_debug_message = "";
    r_bag_selection = &bag_selection;

    if (argc == 3) {
        if (!strcmp(argv[1], "--numtrainers")) {
            world.set_num_trainers_origin((std::int16_t)(std::atoi(argv[2]) & 0x7FFF));
        }
    }

    set_overworld_map(200, 200);

    while (!flag_has_quit) {
        switch (game_state) {
        case GAME_STATE_BAG:
            canvas.draw_screen_bag((TrainerPlayer *)r_trainer_map->get_trainer_by_id(0), *r_bag_selection);
            canvas.render();
            process_screen_bag();
            break;
        case GAME_STATE_FIRST_POKEMON:
            process_first_pokemon();
            break;
        case GAME_STATE_MAP:
            canvas.draw_screen_map(*r_terrain_map, *r_trainer_map, r_map_debug_message, world.get_x(), world.get_y());
            canvas.render();
            process_screen_map();
            break;
        case GAME_STATE_TRAINER_LIST:
            canvas.draw_screen_trainer_list(*r_trainer_map, scroll_trainer_list);
            canvas.render();
            process_screen_trainer_list();
            break;
        case GAME_STATE_CENTER:
            canvas.draw_screen_center();
            canvas.render();
            process_screen_center();
            break;
        case GAME_STATE_MARKET:
            canvas.draw_screen_market();
            canvas.render();
            process_screen_market();
            break;
        case GAME_STATE_BATTLE:
            process_screen_battle();
            break;
        default: // don't know how we got here, but let's try and fix it
            change_game_state(GAME_STATE_MAP);
        }
    }

    Database::end();
    return 0;
}