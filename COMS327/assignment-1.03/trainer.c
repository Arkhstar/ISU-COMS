#include "trainer.h"

// initialize a player_character struct.
//
// Parameters:
//  - player_character *pc: a pointer to the player character struct
//      to initialize.
//
// Returns:
//  - int:  success flag
int init_player_character(player_character *pc) {
    pc->x = 0;
    pc->y = 0;

    return 0;
}

// 'resets' the player character's position to be exactly the center
// of town (or where the town would be if no town was generated), of
// the current terrain map.
//
// Parameters:
//  - player_character *pc: the player character to reposition.
//  - world *w: the world struct of the game world.
//
// Returns:
//  - int:  success flag
int reset_player_character_position(player_character *pc, world *w) {
    terrain t;

    if (get_world_terrain(w, w->cur_x, w->cur_y, &t)) {
        return -1;
    }

    // compute a starting position for the player
    pc->y = (((t.seed << 2) ^ t.seed) & 0x7F) % 9 + 6;
    pc->x = (((t.seed << 3) ^ t.seed) & 0x7F) % 66 + 7;

    return 0;
}

// the comparator for the pathfinding algorithm. compares the distance
// of two pathfind_node structs.
//
// Parameters:
//  - const void *key:  expected to be a pointer to pathfind_node.
//  - const void *with: expected to be a pointer to pathfind_node.
int32_t pathfind_comp(const void *key, const void *with) {
    return (int32_t)((pathfind_node *)key)->d - (int32_t)((pathfind_node *)with)->d;
}

// construct the cost map (or distance map, as it is referred to
// in the assignment description) for a given npc type using Dijkstra's
// Algorithm. The specific implementation was derived from Prof. Sheaffer's
// implementation for path generation and the pseudocode available on
// Wikipedia (as linked in the assignment), along with copious amounts of blood
// and tears. makes use of the Fibonacci heap implementation provided by
// Prof. Sheaffer.
//
// Parameters:
//  - player_character pc:  the player character to reference for pathfinding.
//      is used as the 'source' for the algorithm.
//  - world w:  the world struct of the game world; used to determine tile
//      types for costs.
//  - travel_type traveller:    the type of character for referencing the
//      travel cost table. Can be for the PC, Hiker, Rival/Other, or Swimmer.
//  - int16_t *map: out variable; is updated to store the cost map. expected
//      to be an array of 1680 16-bit integers, as is prior convention.
//
// Returns:
//  - int:  success flag
int get_npc_cost_map(player_character pc, world w, travel_type traveller, int16_t *map) {
    int8_t x, nx, y, ny;
    int16_t c;
    heap_t h;
    pathfind_node nodes[21][80];
    pathfind_node *cur;
    terrain t;

    // valid movement direction offsets
    static const int DX[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
    static const int DY[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
    
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            nodes[y][x].d = INT16_MAX;
            nodes[y][x].x = x;
            nodes[y][x].y = y;
            nodes[y][x].hn = NULL;
        }
    }
    heap_init(&h, pathfind_comp, NULL);

    nodes[pc.y][pc.x].d = 0;

    nodes[pc.y][pc.x].hn = heap_insert(&h, &nodes[pc.y][pc.x]);

    while ((cur = heap_remove_min(&h))) {
        cur->hn = NULL;
        if (cur->d == INT16_MAX) {
            continue;
        }
        for (x = 0; x < 8; x++) {
            nx = cur->x + DX[x];
            ny = cur->y + DY[x];
            if (nx < 0 || nx >= 80 || ny < 0 || ny >= 21) {
                continue;
            }
            get_world_terrain(&w, w.cur_x, w.cur_y, &t);
            c = TRAVEL_TIME_TABLE[traveller][t.tiles[ny * 80 + nx]];
            if (c <= 0 || c >= INT16_MAX) {
                continue;
            }
            if ((int32_t)cur->d + (int32_t)c > INT16_MAX) {
                c = INT16_MAX;
            }
            else {
                c += cur->d;
            }
            if (c < nodes[ny][nx].d) {
                nodes[ny][nx].d = c;
                if (!nodes[ny][nx].hn) {
                    nodes[ny][nx].hn = heap_insert(&h, &nodes[ny][nx]);
                }
                else {
                    heap_decrease_key_no_replace(&h, nodes[ny][nx].hn);
                }
            }
        }
    }

    heap_delete(&h);

    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            *(map + y * 80 + x) = nodes[y][x].d;
        }
    }

    return 0;
}

// print the cost map (or distance map as it is called in
// the assignment) to the terminal window. note that since the
// terrain map is supposed to take up the entire terminal window
// length-wise, and the cost map requires multiple characters per
// tile, it will almost assuredly require more than one rows worth
// of window space to print each row of the table.
//
// Parameters:
//  - int16_t *map: the cost map array to print.
//  - char label[]: a string label to print alongside the
//      map. can be used to clarify which cost map is being
//      displayed.
void print_npc_cost_map(int16_t *map, char label[]) {
    int8_t y, x;
    int16_t entry;
    printf("%s\n", label);
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 80; x++) {
            entry = *(map + y * 80 + x);
            /*
             * the theoretical longest shortest path between any two tiles
             * will be at most 78 tiles long. since the largest moveable
             * tile cost is 50, we can compute the largest moveable distance
             * to be 3900 units. however, a number of this size is realistically
             * unachievable, and the actual values should be much smaller (1560
             * would be a would be a closer approximation). therefore, any distance
             * greater than 3900 should be INT_MAX, or infinity, and thus impassable.
             * as such, we can arbitrarially pick a number 3900 < N < INT_MAX to
             * make the distinction between a finite and infinite distance. I chose
             * 16000, which is approximately 4x greater than the maximum moveable
             * cost and approximately 4x smaller than INT_MAX (as we are using
             * 16-bit ints).
             */
            if (entry > 16000) {
                printf(" --"); // infinity distance, impassable tile
            }
            else {
                printf(" %02d", entry % 100);
            }
        }
        printf("\n");
    }
    return;
}