#ifndef _SPLASH_H
#define _SPLASH_H

#include "backbuffer.h"
#include "input.h"

void do_splash(BackBuffer &bbuf, InputHandler &input) {
    bbuf.cls(CPID_BLACK);

    // border
    unsigned x, y;
    for (x = 0; x < 3; x++) {
        for (y = 1; y < bbuf.HEIGHT - 1; y++) {
            bbuf.set(x + 1,              y, ((y - x) & 2) ? CPID_YELLOW : CPID_BLACK);
            bbuf.set(bbuf.WIDTH - x - 2, y, ((y - x) & 2) ? CPID_YELLOW : CPID_BLACK);
        }
    }
    for (y = 0; y < 3; y++) {
        for (x = 4; x < bbuf.WIDTH - 4; x++) {
            bbuf.set(x, y + 1,               ((x - y + 1) & 2) ? CPID_BLACK : CPID_YELLOW);
            bbuf.set(x, bbuf.HEIGHT - y - 2, ((x - y + 1) & 2) ? CPID_BLACK : CPID_YELLOW);
        }
    }
    bbuf.draw_P( 7,  6, CPID_WHITE);
    bbuf.draw_L(12,  6, CPID_WHITE);
    bbuf.draw_E(17,  6, CPID_WHITE);
    bbuf.draw_A(22,  6, CPID_WHITE);
    bbuf.draw_S(27,  6, CPID_WHITE);
    bbuf.draw_E(32,  6, CPID_WHITE);
    bbuf.draw_E(42,  6, CPID_WHITE);
    bbuf.draw_N(47,  6, CPID_WHITE);
    bbuf.draw_S(52,  6, CPID_WHITE);
    bbuf.draw_U(57,  6, CPID_WHITE);
    bbuf.draw_R(62,  6, CPID_WHITE);
    bbuf.draw_E(67,  6, CPID_WHITE);
    bbuf.draw_T( 7, 13, CPID_WHITE);
    bbuf.draw_H(12, 13, CPID_WHITE);
    bbuf.draw_E(17, 13, CPID_WHITE);
    bbuf.draw_E(27, 13, CPID_WHITE);
    bbuf.draw_N(32, 13, CPID_WHITE);
    bbuf.draw_T(37, 13, CPID_WHITE);
    bbuf.draw_I(42, 13, CPID_WHITE);
    bbuf.draw_R(47, 13, CPID_WHITE);
    bbuf.draw_E(52, 13, CPID_WHITE);
    bbuf.draw_S( 7, 20, CPID_WHITE);
    bbuf.draw_C(12, 20, CPID_WHITE);
    bbuf.draw_R(17, 20, CPID_WHITE);
    bbuf.draw_E(22, 20, CPID_WHITE);
    bbuf.draw_E(27, 20, CPID_WHITE);
    bbuf.draw_N(32, 20, CPID_WHITE);
    bbuf.draw_I(42, 20, CPID_WHITE);
    bbuf.draw_S(47, 20, CPID_WHITE);
    bbuf.draw_V( 7, 27, CPID_WHITE);
    bbuf.draw_I(12, 27, CPID_WHITE);
    bbuf.draw_S(17, 27, CPID_WHITE);
    bbuf.draw_I(22, 27, CPID_WHITE);
    bbuf.draw_B(27, 27, CPID_WHITE);
    bbuf.draw_L(32, 27, CPID_WHITE);
    bbuf.draw_E(37, 27, CPID_WHITE);

    bbuf.draw_P( 7, 109, CPID_WHITE);
    bbuf.draw_R(12, 109, CPID_WHITE);
    bbuf.draw_E(17, 109, CPID_WHITE);
    bbuf.draw_S(22, 109, CPID_WHITE);
    bbuf.draw_S(27, 109, CPID_WHITE);
    bbuf.draw_S(37, 109, CPID_LGRAY);
    bbuf.draw_P(42, 109, CPID_LGRAY);
    bbuf.draw_A(47, 109, CPID_LGRAY);
    bbuf.draw_C(52, 109, CPID_LGRAY);
    bbuf.draw_E(57, 109, CPID_LGRAY);
    bbuf.draw_T(67, 109, CPID_WHITE);
    bbuf.draw_O(72, 109, CPID_WHITE);
    bbuf.draw_C(82, 109, CPID_WHITE);
    bbuf.draw_O(87, 109, CPID_WHITE);
    bbuf.draw_N(92, 109, CPID_WHITE);
    bbuf.draw_T(97, 109, CPID_WHITE);
    bbuf.draw_I(102, 109, CPID_WHITE);
    bbuf.draw_N(107, 109, CPID_WHITE);
    bbuf.draw_U(112, 109, CPID_WHITE);
    bbuf.draw_E(117, 109, CPID_WHITE);

    int i;
    while (i != ' ') {
        bbuf.present();
        if (input.has_input()) {
            i = input.poll();
        }
    }
}

#endif