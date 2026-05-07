#include <stdlib.h>
#include <time.h>

#include "world.h"

int main(int argc, char *argv[]) {
    char cmd;
    int16_t pos_x, pos_y;
    char *msg[80];
    world w;
    terrain t;

    srand(time(NULL));

    cmd = '\0';
    *msg = "\0";
    pos_x = pos_y = 200;

    init_world(&w);

    while (cmd != 'q' && cmd != 'Q') {
        printf("\n");
        get_world_terrain(&w, pos_x, pos_y, &t);
        print_terrain(&t);
        printf("%s\nCurrent position (%4dxE,%4dxN). Command: ", *msg, pos_x-200, pos_y-200);
        scanf(" %c", &cmd);
        *msg = "\0"; // clear message

        switch(cmd) {
        case 'q':
        case 'Q':
            break; // quit, so do nothing
        case 'n':
        case 'N':
            if (pos_y > 0) {
                pos_y--;
            }
            else {
                *msg = "Cannot move North.";
            }
            break;
        case 's':
        case 'S':
            if (pos_y < 400) {
                pos_y++;
            }
            else {
                *msg = "Cannot move South.";
            }
            break;
        case 'w':
        case 'W':
            if (pos_x > 0) {
                pos_x--;
            }
            else {
                *msg = "Cannot move West.";
            }
            break;
        case 'e':
        case 'E':
            if (pos_x < 400) {
                pos_x++;
            }
            else {
                *msg = "Cannot move East.";
            }
            break;
        case 'f':
        case 'F':
            if (scanf("%hd %hd", &pos_x, &pos_y) != 2 ||
                pos_x < -200 || pos_x > 200 || pos_y < -200 || pos_y > 200) {
                *msg = "Invalid fly command.";

                // reset to last position
                pos_x = t.world_x;
                pos_y = t.world_y;
            }
            else {
                pos_x += 200;
                pos_y += 200;
            }
            break;
        default:
            *msg = "Unknown command.";
        }
    }

    free_world(&w);

    return 0;
}