#pragma once
#include "font.hpp"
#include "session.hpp"
#include <SDL.h>

// 128 logical pixels at integer 3x scale, leaving room for HUD and hints.
static SDL_Surface *screen;
static void box(int x, int y, int w, int h, int rgb) {
    SDL_Rect r{x, y, w, h};
    SDL_FillRect(screen, &r, rgb);
}
void rect(float x, float y, float w, float h, int rgb) {
    box(128 + 3 * int(std::round(x)), 48 + 3 * int(std::round(y)), 3 * int(std::round(w)),
        3 * int(std::round(h)), rgb);
}
void circle(float x, float y, float radius, int rgb) {
    int r = std::round(radius);
    for (int i = -r; i <= r; i++) {
        int dx = std::sqrt(r * r - i * i);
        rect(x - dx, y + i, 2 * dx + 1, 1, rgb);
    }
}
static void label(int center, int y, const std::string &str, int color, int size) {
    int x = center - (int(str.size()) * 5 - 1) * size / 2;
    for (char c : str) {
        int idx = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : -1;
        unsigned bits = idx >= 0 ? font[idx] : c == '+' ? 0x04e40 : 0;
        for (int k = 0; k < 20; k++)
            if ((bits >> k) & 1)
                box(x + k % 4 * size, y + k / 4 * size, size, size, color);
        x += 5 * size;
    }
}
void text(float x, float y, const std::string &str, int color) {
    label(128 + int(x * 3), 48 + int(y * 3) - 7, str, color, 3);
}
static void draw(const Session &s) {
    constexpr int dark = 0x090d1c, white = 0xf5f9ff, gold = 0xffdb66;
    int accent = s.info.accent;
    Game &g = *s.game;
    box(0, 0, 640, 480, dark);
    box(124, 44, 392, 392, 0x293655);
    for (int x : {124, 488})
        for (int y : {44, 432})
            box(x, y, 28, 4, accent);
    SDL_Rect field{128, 48, 384, 384};
    SDL_SetClipRect(screen, &field);
    rect(0, 0, 128, 128, 0x020514);
    if (&s.info != &titles[2]) {
        for (int i = 1; i <= 64; i++) {
            int y = (i * i * 31 + g.ticks * (i % 3 + 1) / 4) % 128;
            rect(i * 67 % 128, y, 1, 1, i % 3 ? 0x33405c : 0x7584a5);
        }
    }
    g.draw();
    for (auto &p : g.sparks)
        rect(p.x, p.y, 1, 1, p.color);
    for (auto &a : g.awards)
        text(a.x, a.y, "+" + std::to_string(a.value), gold);
    SDL_SetClipRect(screen, nullptr);
    label(320, 12, s.state == Session::Title ? "ONE BUTTON FOR ALL" : s.info.name, accent, 4);
    label(62, 157, "SCORE", accent, 3);
    label(578, 157, "BEST", gold, 3);
    auto number = [](int x, int n) {
        auto v = std::to_string(n);
        label(x, 184, v, 0xf5f9ff, v.size() > 7 ? 2 : 3);
    };
    number(62, s.displayedScore());
    number(578, std::max(g.score, s.record));
    if (g.multiplier > 1)
        label(62, 240, "X" + std::to_string(g.multiplier), gold, 3);
    if (s.state == Session::Replay)
        label(578, 240, "REPLAY", accent, 3);
    else if (s.state != Session::Playing) {
        box(160, 184, 320, 112, dark);
        box(160, 184, 320, 3, accent);
        box(160, 293, 320, 3, accent);
        label(320, 205,
              s.state == Session::Title   ? s.info.name
              : s.state == Session::Pause ? "PAUSED"
                                          : "GAME OVER",
              white, 6);
        label(320, 259, s.state == Session::Pause ? "START TO RESUME" : "A TO PLAY", gold, 3);
    }
    label(320, 451, s.dirty ? "SAVE FAILED" : s.info.hint, s.dirty ? gold : accent, 3);
}
