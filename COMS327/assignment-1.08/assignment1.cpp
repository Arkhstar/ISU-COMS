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

void change_game_state(const GameState &new_state) {
    if (!(new_state == GAME_STATE_TRAINER_LIST || *r_game_state == GAME_STATE_TRAINER_LIST)) {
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

    heap = r_turn_queue;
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
    input = get_input();
    if (input == '<') {
        change_game_state(GAME_STATE_MAP);
    }
}
void process_screen_market() {
    int input;
    input = get_input();
    if (input == '<') {
        change_game_state(GAME_STATE_MAP);
    }
}
void process_screen_battle() {
    int input;
    input = get_input();
    if (input == 27) { // escape
        if (r_opponent->allow_capture()) {
            Pokemon *p = r_opponent->get_pokemon()[0]; // the wild pokemon
            Pokemon *dup = new Pokemon(*p); // create a duplicate for ourself, since the wild one will be destroyed
            r_world->get_pc()->give_pokemon(dup);
        }
        r_opponent->defeat();
        change_game_state(GAME_STATE_MAP);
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

    if (argc == 3) {
        if (!strcmp(argv[1], "--numtrainers")) {
            world.set_num_trainers_origin((std::int16_t)(std::atoi(argv[2]) & 0x7FFF));
        }
    }

    set_overworld_map(200, 200);

    while (!flag_has_quit) {
        switch (game_state) {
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
            canvas.draw_screen_battle(const_cast<Trainer *>(r_opponent));
            canvas.render();
            process_screen_battle();
            break;
        default: // don't know how we got here, but let's try and fix it
            change_game_state(GAME_STATE_MAP);
        }
    }

    Database::end();
    return 0;
}