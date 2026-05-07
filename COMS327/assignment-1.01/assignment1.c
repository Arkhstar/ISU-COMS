#include <stdlib.h>
#include <time.h>

#include "terrain.h"

int main(int argc, char *argv[]) {
    terrain t;
    int64_t seed;

    srand(time(NULL));

    // generate the 64-bit seed
    seed = rand();
    seed <<= 32;
    seed |= rand();

    generate_terrain(&t, seed);

    print_terrain(&t);
    return 0;
}