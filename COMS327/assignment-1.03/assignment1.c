#include <stdlib.h>
#include <time.h>

#include "trainer.h"

int main(int argc, char *argv[]) {
    //char cmd;
    //char *msg[80];
    //int16_t f_x, f_y;
    world w;
    player_character pc;

    int16_t npc_cost_map[1680];

    srand(time(NULL));

    //cmd = '\0';
    //*msg = "\0";

    init_world(&w);
    init_player_character(&pc);

    reset_player_character_position(&pc, &w);
    update_world_map(&w, pc.x, pc.y);
    print_world_map(&w);

    get_npc_cost_map(pc, w, TRAVEL_TYPE_HIKER, npc_cost_map);
    print_npc_cost_map(npc_cost_map, "Hiker:");
    
    get_npc_cost_map(pc, w, TRAVEL_TYPE_LAND, npc_cost_map);
    print_npc_cost_map(npc_cost_map, "Rival:");


    /*
    while (cmd != 'q' && cmd != 'Q') {
        printf("\n");
        update_world_map(&w);
        print_world_map(&w);
        printf("%s\nCurrent position (%4dxE,%4dxN). Command: ", *msg, w.cur_x-200, w.cur_y-200);
        scanf(" %c", &cmd);
        *msg = "\0"; // clear message

        switch(cmd) {
        case 'q':
        case 'Q':
            break; // quit, so do nothing
        case 'n':
        case 'N':
            if (w.cur_y > 0) {
                w.cur_y--;
            }
            else {
                *msg = "Cannot move North.";
            }
            break;
        case 's':
        case 'S':
            if (w.cur_y < 400) {
                w.cur_y++;
            }
            else {
                *msg = "Cannot move South.";
            }
            break;
        case 'w':
        case 'W':
            if (w.cur_x > 0) {
                w.cur_x--;
            }
            else {
                *msg = "Cannot move West.";
            }
            break;
        case 'e':
        case 'E':
            if (w.cur_x < 400) {
                w.cur_x++;
            }
            else {
                *msg = "Cannot move East.";
            }
            break;
        case 'f':
        case 'F':
            if (scanf("%hd %hd", &f_x, &f_y) != 2 ||
                f_x < -200 || f_x > 200 || f_x < -200 || f_x > 200) {
                *msg = "Invalid fly command.";
            }
            else {
                w.cur_x = f_x + 200;
                w.cur_y = f_y + 200;
            }
            break;
        default:
            *msg = "Unknown command.";
        }
    }*/

    free_world(&w);

    return 0;
}