#include <cstdint>
#include <vector>
#include <cstdlib>
#include <chrono>
#include <cmath>

#include "input.h"
#include "backbuffer.h"
#include "splash.h"

#define _TURN_LOGIC(f, b) {                              \
    if (dir == (b)) {                                    \
        if (mag > 1) {                                   \
            mag -= 1;                                    \
        }                                                \
    }                                                    \
    else if (dir == (f)) {                               \
        mag = ((mag < MAX_MAG) ? (mag + 1) : (MAX_MAG)); \
    }                                                    \
    else {                                               \
        dir = (f);                                       \
        if (mag <= 1) {                                  \
            mag = 1;                                     \
        }                                                \
        else {                                           \
            mag -= 1;                                    \
        }                                                \
    }                                                    \
}

static const int DIR_DX[] = {  0,  1,  0, -1 };
static const int DIR_DY[] = { -1,  0,  1,  0 };

struct AIEval {
    unsigned direction;
    bool safe;
    int player_dist;
    int danger_dist;
};

class Biker {
public:
    Biker(unsigned x_pos, unsigned y_pos) :
    x(x_pos), y(y_pos),
    dir(4), mag(0),
    is_dead(false),
    trail_circular_idx(0) {
        unsigned i;
        for (i = 0; i < TRAIL_LENGTH; i++) {
            trail[i][0] = BackBuffer::WIDTH + 1;
            trail[i][1] = BackBuffer::HEIGHT + 1;
        }
    }
    ~Biker() {}

    static const unsigned TRAIL_LENGTH = 256;

    unsigned x, y;
    unsigned dir, mag;
    bool is_dead;
    const unsigned MAX_MAG = 5;

    unsigned trail[TRAIL_LENGTH][2];
    unsigned trail_circular_idx;
    
    void update(Biker &other) {
        if (dir >= 4) return;
        unsigned i = 0, j;
        if (mag > 0) {
            for (; i < mag; i++) {
                x = (unsigned)(((int)x + DIR_DX[dir]) + BackBuffer::WIDTH) % BackBuffer::WIDTH;
                y = (unsigned)(((int)y + DIR_DY[dir]) + BackBuffer::HEIGHT) % BackBuffer::HEIGHT;
                trail[trail_circular_idx][0] = x;
                trail[trail_circular_idx][1] = y;
                trail_circular_idx = (trail_circular_idx + 1) % (TRAIL_LENGTH);
                for (j = 0; j < TRAIL_LENGTH; j++) {
                    if (((Biker::TRAIL_LENGTH + trail_circular_idx - j) % Biker::TRAIL_LENGTH >= 15 &&
                        trail[j][0] == x && trail[j][1] == y) ||
                    (other.trail[j][0] == x && other.trail[j][1] == y)) {
                        die();
                    }
                }
                if (x == other.x && y == other.y) {
                    die();
                    other.die();
                }
            }
        }
        for (; i < MAX_MAG; i++) {
            trail[trail_circular_idx][0] = BackBuffer::WIDTH + 1;
            trail[trail_circular_idx][1] = BackBuffer::HEIGHT + 1;
            trail_circular_idx = (trail_circular_idx + 1) % (TRAIL_LENGTH);
        }
    }

    void die() {
        is_dead = true;
        //std::this_thread::sleep_for(std::chrono::duration<double>(0.5f)); // hit stop effect
    }

    void explode(BackBuffer &bbuf) {
        // draw explosion
        int i, j;
        int dx, dy;
        for (i = (int)y - 6; i < (int)y + 7; i++) {
            for (j = (int)x - 6; j < (int)x + 7; j++) {
                if (i < 0 || j < 0 || i >= (int)BackBuffer::HEIGHT || j >= (int)BackBuffer::WIDTH) continue;
                dx = j - (int)x;
                dy = i - (int)y;
                if (dx * dx + dy * dy <= 36) {
                    bbuf.set(j, i, (rand() & 3) ? (CPID_RED) : ((rand() & 3) ? (CPID_ORANGE) : (CPID_YELLOW)));
                }
            }
        }
    }
    
    void turn_up() {
        _TURN_LOGIC(0, 2);
    }
    void turn_down() {
        _TURN_LOGIC(2, 0);
    }
    void turn_left() {
        _TURN_LOGIC(3, 1);
    }
    void turn_right() {
        _TURN_LOGIC(1, 3);
    }

    void ai(const Biker &player) {
        void (Biker::*turn_method[])(void) = {
            &Biker::turn_up, &Biker::turn_right,
            &Biker::turn_down, &Biker::turn_left
        };
        unsigned tx = (BackBuffer::WIDTH  + player.x + 4 * DIR_DX[player.dir]) % BackBuffer::WIDTH;
        unsigned ty = (BackBuffer::HEIGHT + player.y + 4 * DIR_DY[player.dir]) % BackBuffer::HEIGHT;
        unsigned legal_dirs[3] = { dir & 3, (dir + 1) & 3, (dir + 3) & 3 };
        AIEval ai_evals[3] = { {0}, {0}, {0} };
        int ec = 0;
        int i;
        for (i = 0; i < 3; i++) {
            unsigned check_dir = legal_dirs[i];
            unsigned nx = ((int)x + DIR_DX[check_dir] + BackBuffer::WIDTH) % BackBuffer::WIDTH;
            unsigned ny = ((int)y + DIR_DY[check_dir] + BackBuffer::HEIGHT) % BackBuffer::HEIGHT;
            bool dir_is_safe = true;
            int dist_to_danger = 0;
            unsigned lookahead_x = nx, lookahead_y = ny;
            int step;
            for (step = 0; step < (int)mag + 2; step++) {
                if (blocked_cell(lookahead_x, lookahead_y, *this, player)) {
                    dir_is_safe = false;
                    break;
                }
                lookahead_x = ((int)lookahead_x + DIR_DX[check_dir] + BackBuffer::WIDTH) % BackBuffer::WIDTH;
                lookahead_y = ((int)lookahead_y + DIR_DY[check_dir] + BackBuffer::HEIGHT) % BackBuffer::HEIGHT;
                dist_to_danger++;
            }
            int dx = (int)nx - (int)tx;
            int dy = (int)ny - (int)ty;
            ai_evals[ec++] = { check_dir, dir_is_safe, (dx * dx + dy * dy), dist_to_danger };
        }
        int best = -1;
        // always prioritize a safe option that optimizes player dist
        for (i = 0; i < ec; i++) {
            if (ai_evals[i].safe) {
                if (best < 0 || ai_evals[i].player_dist < ai_evals[best].player_dist) best = i;
            }
        }
        // if there is no safe option, then minimize danger
        if (best < 0) {
            for (i = 0; i < ec; i++) {
                if (best < 0 || ai_evals[i].danger_dist > ai_evals[best].danger_dist) best = i;
            }
        }
        ((*this).*turn_method[ai_evals[best].direction])();
        mag = (mag > MAX_MAG - 2) ? (MAX_MAG - 2) : mag;
    }


    static bool blocked_cell(unsigned cell_x, unsigned cell_y, const Biker &a, const Biker &b) {
        if (cell_x >= BackBuffer::WIDTH || cell_y >= BackBuffer::HEIGHT) return true; // OoB
        if ((cell_x == a.x && cell_y == a.y) || (cell_x == b.x && cell_y == b.y)) return true; // direct collision
        unsigned i;
        for (i = 0; i < TRAIL_LENGTH; i++) {
            if ((a.trail[i][0] == cell_x && a.trail[i][1] == cell_y) ||
            (b.trail[i][0] == cell_x && b.trail[i][1] == cell_y)) {
                return true; // trail collision
            }
        }
        return false;
    }
};

int main(int argc, char *argv[]) {
    initscr();
    raw();
    noecho();
    curs_set(0);
    start_color();
    init_color_pairs();

    InputHandler input;
    BackBuffer buffer;
    input.start(); // start input thread

    using Clock    = std::chrono::steady_clock;
    using Duration = std::chrono::duration<double>;
    const Duration frame_length(1.0 / 20.0); // fps cap

    do_splash(buffer, input);
    buffer.transin_slide();

    Biker player(2, 2);
    Biker enemy(BackBuffer::WIDTH - 3, BackBuffer::HEIGHT - 3);
    unsigned trail_idx, text_idx, explosion_idx;
    text_idx = explosion_idx = 0;

    bool quit = false;
    do {
        auto frame_start = Clock::now();
        if (!player.is_dead && !enemy.is_dead) {
            // main game loop
            while (input.has_input()) {
                int in_key = input.poll();
                switch (in_key) {
                    case 'Q':
                        quit = true;
                        break;
                    case 'w':
                    case 'W':
                        player.turn_up();
                        break;
                    case 's':
                    case 'S':
                        player.turn_down();
                        break;
                    case 'a':
                    case 'A':
                        player.turn_left();
                        break;
                    case 'd':
                    case 'D':
                        player.turn_right();
                        break;
                }
            }
            player.update(enemy);
            if (player.mag > 0) enemy.ai(player); // don't run ai unless player has started
            enemy.update(player);
            buffer.cls();
            for (trail_idx = 0; trail_idx < Biker::TRAIL_LENGTH; trail_idx++) {
                if (enemy.trail[trail_idx][0] >= 0 && enemy.trail[trail_idx][0] < BackBuffer::WIDTH &&
                enemy.trail[trail_idx][1] >= 0 && enemy.trail[trail_idx][1] < BackBuffer::HEIGHT) {
                    buffer.set(enemy.trail[trail_idx][0], enemy.trail[trail_idx][1], CPID_RED);
                }
                if (player.trail[trail_idx][0] >= 0 && player.trail[trail_idx][0] < BackBuffer::WIDTH &&
                player.trail[trail_idx][1] >= 0 && player.trail[trail_idx][1] < BackBuffer::HEIGHT) {
                    buffer.set(player.trail[trail_idx][0], player.trail[trail_idx][1],
                        ((Biker::TRAIL_LENGTH + player.trail_circular_idx - trail_idx) % Biker::TRAIL_LENGTH < 15) ?
                        CPID_DBLUE :
                        CPID_MBLUE
                    );
                }
            }
            buffer.set(enemy.x, enemy.y, CPID_ORANGE);
            buffer.set(player.x, player.y, CPID_LLBLUE);
            buffer.present();
        }
        else {
            // game over screen
            while (input.has_input()) {
                int in_key = input.poll();
                switch (in_key) {
                    case 'Q':
                        quit = true;
                        break;
                }
            }

            buffer.cls();
            for (trail_idx = 0; trail_idx < Biker::TRAIL_LENGTH; trail_idx++) {
                if (enemy.trail[trail_idx][0] >= 0 && enemy.trail[trail_idx][0] < BackBuffer::WIDTH &&
                enemy.trail[trail_idx][1] >= 0 && enemy.trail[trail_idx][1] < BackBuffer::HEIGHT) {
                    buffer.set(enemy.trail[trail_idx][0], enemy.trail[trail_idx][1], CPID_RED);
                }
                if (player.trail[trail_idx][0] >= 0 && player.trail[trail_idx][0] < BackBuffer::WIDTH &&
                player.trail[trail_idx][1] >= 0 && player.trail[trail_idx][1] < BackBuffer::HEIGHT) {
                    buffer.set(player.trail[trail_idx][0], player.trail[trail_idx][1],
                        ((Biker::TRAIL_LENGTH + player.trail_circular_idx - trail_idx) % Biker::TRAIL_LENGTH < 15) ?
                        CPID_DBLUE :
                        CPID_MBLUE
                    );
                }
            }
            buffer.set(enemy.x, enemy.y, CPID_ORANGE);
            buffer.set(player.x, player.y, CPID_LLBLUE);

            if (explosion_idx++ < 32) {
                if (player.is_dead) {
                    player.explode(buffer);
                }

                if (enemy.is_dead) {
                    enemy.explode(buffer);
                }
            }

            ColorPairID tex_col = (text_idx++ & 0x16) ? CPID_WHITE : CPID_TEAL;
            if (player.is_dead && enemy.is_dead) {
                // drop shadow
                buffer.draw_D( 3, 3, CPID_BLACK);
                buffer.draw_R( 8, 3, CPID_BLACK);
                buffer.draw_A(13, 3, CPID_BLACK);
                buffer.draw_W(18, 3, CPID_BLACK);

                buffer.draw_D( 2, 2, tex_col);
                buffer.draw_R( 7, 2, tex_col);
                buffer.draw_A(12, 2, tex_col);
                buffer.draw_W(17, 2, tex_col);
            }
            else if (player.is_dead) {
                // drop shadow
                buffer.draw_D( 3,  3, CPID_BLACK);
                buffer.draw_E( 8,  3, CPID_BLACK);
                buffer.draw_F(13,  3, CPID_BLACK);
                buffer.draw_E(18,  3, CPID_BLACK);
                buffer.draw_A(23,  3, CPID_BLACK);
                buffer.draw_T(28,  3, CPID_BLACK);

                buffer.draw_D( 2,  2, tex_col);
                buffer.draw_E( 7,  2, tex_col);
                buffer.draw_F(12,  2, tex_col);
                buffer.draw_E(17,  2, tex_col);
                buffer.draw_A(22,  2, tex_col);
                buffer.draw_T(27,  2, tex_col);
            }
            else {
                // drop shadow
                buffer.draw_V( 3,  3, CPID_BLACK);
                buffer.draw_I( 8,  3, CPID_BLACK);
                buffer.draw_C(13,  3, CPID_BLACK);
                buffer.draw_T(18,  3, CPID_BLACK);
                buffer.draw_O(23,  3, CPID_BLACK);
                buffer.draw_R(28,  3, CPID_BLACK);
                buffer.draw_Y(33,  3, CPID_BLACK);


                buffer.draw_V( 2,  2, tex_col);
                buffer.draw_I( 7,  2, tex_col);
                buffer.draw_C(12,  2, tex_col);
                buffer.draw_T(17,  2, tex_col);
                buffer.draw_O(22,  2, tex_col);
                buffer.draw_R(27,  2, tex_col);
                buffer.draw_Y(32,  2, tex_col);
            }

            buffer.present();
        }
        auto time_elapsed = Clock::now() - frame_start;
        auto time_remaining = frame_length - time_elapsed;
        if (time_remaining > Duration::zero()) {
            std::this_thread::sleep_for(time_remaining);
        }
    } while(!quit);

    input.stop(); // kill input thread
    endwin();
    return 0;
}