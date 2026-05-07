#ifndef _BACKBUFFER_H
#define _BACKBUFFER_H

#include <cstdint>
#include <vector>
#include <unistd.h>
#include <ncurses.h>

enum ColorPairID {
    CPID_BLACK = 1,
    CPID_PURPLE,
    CPID_RED,
    CPID_ORANGE,
    CPID_YELLOW,
    CPID_LGREEN,
    CPID_DGREEN,
    CPID_TEAL,
    CPID_DBLUE,
    CPID_MBLUE,
    CPID_LBLUE,
    CPID_LLBLUE,
    CPID_WHITE,
    CPID_LGRAY,
    CPID_MGRAY,
    CPID_DGRAY
};

std::int16_t new_custom_color(const std::uint32_t argb) {
    static std::int16_t color_id = COLOR_WHITE;
    init_color(++color_id, (int)(((argb >> 16) & 0xff) * 3.90625), (int)(((argb >> 8) & 0xff) * 3.90625), (int)((argb & 0xff)) * 3.90625);
    return color_id;
}
void init_color_pairs() {
    std::int16_t black  = new_custom_color(0x1a1c2c);
    std::int16_t purple = new_custom_color(0x5d275d);
    std::int16_t red    = new_custom_color(0xb13e53);
    std::int16_t orange = new_custom_color(0xef7d57);
    std::int16_t yellow = new_custom_color(0xffcd75);
    std::int16_t lgreen = new_custom_color(0xa7f070);
    std::int16_t dgreen = new_custom_color(0x38b764);
    std::int16_t teal   = new_custom_color(0x257179);
    std::int16_t dblue  = new_custom_color(0x29366f);
    std::int16_t mblue  = new_custom_color(0x3b5dc9);
    std::int16_t lblue  = new_custom_color(0x41a6f6);
    std::int16_t llblue = new_custom_color(0x73eff7);
    std::int16_t white  = new_custom_color(0xf4f4f4);
    std::int16_t lgray  = new_custom_color(0x94b0c2);
    std::int16_t mgray  = new_custom_color(0x566c86);
    std::int16_t dgray  = new_custom_color(0x333c57);

    init_pair(CPID_BLACK,  black, black);
    init_pair(CPID_PURPLE, black, purple);
    init_pair(CPID_RED,    black, red);
    init_pair(CPID_ORANGE, black, orange);
    init_pair(CPID_YELLOW, black, yellow);
    init_pair(CPID_LGREEN, black, lgreen);
    init_pair(CPID_DGREEN, black, dgreen);
    init_pair(CPID_TEAL,   black, teal);
    init_pair(CPID_DBLUE,  black, dblue);
    init_pair(CPID_MBLUE,  black, mblue);
    init_pair(CPID_LBLUE,  black, lblue);
    init_pair(CPID_LLBLUE, black, llblue);
    init_pair(CPID_WHITE,  black, white);
    init_pair(CPID_LGRAY,  black, lgray);
    init_pair(CPID_MGRAY,  black, mgray);
    init_pair(CPID_DGRAY,  black, dgray);
}

class BackBuffer {
public:
    BackBuffer() :
    current(HEIGHT, std::vector<std::int16_t>(WIDTH, 1)),
    previous(HEIGHT, std::vector<std::int16_t>(WIDTH, 0)) {
        hwnd = newwin(HEIGHT, WIDTH*2, 0, 0);
        box(hwnd, 0, 0);
        wrefresh(hwnd);
    }

    ~BackBuffer() {
        delwin(hwnd);
    }

    void cls(const std::int16_t fill = 1) {
        for (std::vector<std::int16_t>& row : current) {
            for (std::int16_t& color : row) {
                color = fill;
            }
        }
    }

    void set(unsigned x, unsigned y, const std::int16_t& color) {
        if (x >= WIDTH || y >= HEIGHT) return;
        current[y][x] = color;
    }

    const std::int16_t get(unsigned x, unsigned y) const {
        if (x >= WIDTH || y >= HEIGHT) return 0;
        return current[y][x];
    }

    void draw_A(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 2, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_B(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 2, color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_C(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 4, color);
    }
    void draw_D(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 4, color);

        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
    }
    void draw_E(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 2, color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 4, color);
    }
    void draw_F(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 2, color);

        set(x + 3, y    , color);
    }
    void draw_G(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_H(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y + 2, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_I(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 1, color);
        set(x + 2, y + 2, color);
        set(x + 2, y + 3, color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 4, color);
    }
    void draw_J(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y + 4, color);
        
        set(x + 1, y    , color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 1, color);
        set(x + 2, y + 2, color);
        set(x + 2, y + 3, color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_K(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y + 2, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_L(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y + 4, color);

        set(x + 3, y + 4, color);
    }
    void draw_M(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);

        set(x + 2, y + 3, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_N(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y + 2, color);
        set(x + 2, y + 3, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_O(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_P(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 2, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
    }
    void draw_Q(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 3, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 4, color);
    }
    void draw_R(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 2, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_S(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 2, color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_T(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y    , color);
        set(x + 2, y + 1, color);
        set(x + 2, y + 2, color);
        set(x + 2, y + 3, color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
    }
    void draw_U(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    void draw_V(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);
        
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
    }
    void draw_W(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);
        set(x    , y + 3, color);
        set(x    , y + 4, color);

        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);

        set(x + 2, y + 3, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
        set(x + 3, y + 3, color);
        set(x + 3, y + 4, color);
    }
    // draw_X
    void draw_Y(unsigned x, unsigned y, const std::int16_t& color) {
        set(x    , y    , color);
        set(x    , y + 1, color);
        set(x    , y + 2, color);

        set(x + 1, y    , color);
        set(x + 1, y + 1, color);
        set(x + 1, y + 2, color);
        set(x + 1, y + 3, color);
        set(x + 1, y + 4, color);
        
        set(x + 2, y + 3, color);
        set(x + 2, y + 4, color);

        set(x + 3, y    , color);
        set(x + 3, y + 1, color);
        set(x + 3, y + 2, color);
    }
    // draw_Z

    void transin_slide() {
        unsigned x, y;
        for (y = 0; y < HEIGHT; y++) {
            for (x = 0; x < WIDTH; x++) {
                set(x, y, CPID_BLACK);
            }
            present();
            usleep(50);
        }
        present();
    }

    void present() {
        unsigned x, y;
        for (y = 0; y < HEIGHT; y++) {
            for (x = 0; x < WIDTH; x++) {
                mvwaddch(hwnd, y, x*2, ' ' | COLOR_PAIR(current[y][x]));
                mvwaddch(hwnd, y, x*2+1, ' ' | COLOR_PAIR(current[y][x]));
                previous[y][x] = current[y][x];
            }
        }
        wrefresh(hwnd);
    }

    WINDOW *get_ncwindow() {
        return hwnd;
    }

    static const unsigned WIDTH = 128;
    static const unsigned HEIGHT = 120;
private:
    std::vector<std::vector<std::int16_t>> current;
    std::vector<std::vector<std::int16_t>> previous;

    WINDOW *hwnd;
};

#endif