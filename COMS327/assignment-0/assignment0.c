#include <stdio.h>

#define BOARD_SIZE 5

// global array, which stores all valid moves from each board space
// using bitwise operations. this array is initialized upon calling
// `precompute_moves()`.
int moves[BOARD_SIZE * BOARD_SIZE];

// Compute the validity of all possible moves from all possible positions
// and store the result in the global array `moves`.
void precompute_moves() {
	int x, y, p;

	for (y = 0; y < BOARD_SIZE; y++) {
		for (x = 0; x < BOARD_SIZE; x++) {
			p = x + y * BOARD_SIZE;
			moves[p] = 0;

			// for each possible move, check if it is within the bounds of the
			// board. if it is, then mark the bit in the array. realistically,
			// these should not be written in decimal, but at this scale
			// the difference is largely negligible.
			if (x + 2 < BOARD_SIZE) {
				if (y + 1 < BOARD_SIZE) {
					moves[p] |= 1;
				}
				if (y >= 1) {
					moves[p] |= 2;
				}
			}
			if (x >= 2) {
				if (y + 1 < BOARD_SIZE) {
					moves[p] |= 4;
				}
				if (y >= 1) {
					moves[p] |= 8;
				}
			}
			if (y + 2 < BOARD_SIZE) {
				if (x + 1 < BOARD_SIZE) {
					moves[p] |= 16;
				}
				if (x >= 1) {
					moves[p] |= 32;
				}
			}
			if (y >= 2) {
				if (x + 1 < BOARD_SIZE) {
					moves[p] |= 64;
				}
				if (x >= 1) {
					moves[p] |= 128;
				}
			}
		}
	}
}

/*
 *	recursively compute all knights tours, printing the path once
 *	a tour has been found.
 *
 *	Parameters:
 *		int pos : the current position on the grid. expected to start
 *					as the initial grid space.
 *		int idx : the current index. alternatively this can be thought of
 *					as our current `depth`. expected to start at 0.
 *		int vis : keeps track of visited spaces using bitwise operations.
 *					expected to start at 0, meaning no spaces have been visited.
 *		int *path : the path for the current tour, as an array of
 *					BOARD_SIZE*BOARD_SIZE.
 */
void tour(int pos, int idx, int vis, int *path) {
	int temp;

	// make a mask for the pos-th bit of an integer. since ints are typically
	// 32 bits, we should have enough for the whole 5x5 square grid.
	temp = (1 << pos);

	// use the bit mask to check if we have visited this position before.
	// if we have been in this position before, then backtrack.
	if (vis & temp) {
		return;
	}
	// use the bit mask to mark this position as visited for future recursion.
	vis |= temp;

	// add our current position to the path, then increment our index.
	path[idx++] = pos + 1;

	// if our current index is 25, then we must have filled the path,
	// which implies we have found a tour.
	if (idx == BOARD_SIZE * BOARD_SIZE) {
		for (temp = 0; temp < BOARD_SIZE * BOARD_SIZE - 1; temp++) {
			printf("%d,", path[temp]);
		}
		printf("%d\n", path[BOARD_SIZE * BOARD_SIZE - 1]);
	}
	else {
		temp = moves[pos];
		if (temp & 1) { // x + 2, y + 1
			tour(pos + BOARD_SIZE + 2, idx, vis, path);
		}
		if (temp & 2) { // x + 2, y - 1
			tour(pos - BOARD_SIZE + 2, idx, vis, path);
		}
		if (temp & 4) { // x - 2, y + 1
			tour(pos + BOARD_SIZE - 2, idx, vis, path);
		}
		if (temp & 8) { // x - 2, y - 1
			tour(pos - BOARD_SIZE - 2, idx, vis, path);
		}
		if (temp & 16) { // x + 1, y + 2
			tour(pos + 2 * BOARD_SIZE + 1, idx, vis, path);
		}
		if (temp & 32) { // x - 1, y + 2
			tour(pos + 2 * BOARD_SIZE - 1, idx, vis, path);
		}
		if (temp & 64) { // x + 1, y - 2
			tour(pos - 2 * BOARD_SIZE + 1, idx, vis, path);
		}
		if (temp & 128) { // x - 1, y - 2
			tour(pos - 2 * BOARD_SIZE - 1, idx, vis, path);
		}
	}

	return;
}

int main(int argc, char *argv[]) {
	int i;
	int path[BOARD_SIZE * BOARD_SIZE];
	
	precompute_moves();
	
	for (i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
		tour(i, 0, 0, path);
	}

	return 0;
}