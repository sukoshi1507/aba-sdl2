#pragma once
#include "font.hpp"
#include "session.hpp"
#include <SDL.h>

static int ox, oy, scale;
static SDL_Surface *screen;
static void box(int x, int y, int w, int h, int rgb) {
    SDL_Rect r{x, y, w, h};
    SDL_FillRect(screen, &r, rgb);
}
void rect(float x, float y, float w, float h, int rgb) {
    box(ox + scale * int(std::round(x)), oy + scale * int(std::round(y)),
        scale * int(std::round(w)), scale * int(std::round(h)), rgb);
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
    label(ox + int(x * scale), oy + int(y * scale) - 5 * scale / 2, str, color, scale);
}
void glyph(float x, float y, char c, int color) {
    if (c < 33 || c > 126)
        return;
    unsigned bits = letters[c - 33];
    for (int k = 0; k < 25; k++)
        if ((bits >> k) & 1)
            rect(x + k % 5, y + k / 5, 1, 1, color);
}
static void draw(const Session &s) {
    constexpr int dark = 0x090d1c, white = 0xf5f9ff, gold = 0xffdb66;
    int accent = s.info.accent;
    Game &g = *s.game;
    scale = 3;
    int w = s.info.w * scale, h = s.info.h * scale;
    ox = (640 - w) / 2;
    oy = (480 - h) / 2;
    box(0, 0, 640, 480, dark);
    box(ox - 4, oy - 4, w + 8, h + 8, 0x293655);
    for (int x : {ox - 4, ox + w - 24})
        for (int y : {oy - 4, oy + h})
            box(x, y, 28, 4, accent);
    SDL_Rect field{ox, oy, w, h};
    SDL_SetClipRect(screen, &field);
    rect(0, 0, s.info.w, s.info.h, 0);
    if (!s.puzzle() || s.state != Session::Title)
        g.draw();
    for (auto &p : g.sparks)
        rect(p.x, p.y, 1, 1, p.color);
    for (auto &a : g.awards)
        text(a.x, a.y, "+" + std::to_string(a.value), gold);
    SDL_SetClipRect(screen, nullptr);
    int center = ox / 2;
    int size = ox < 90 ? 2 : 3;
    auto number = [&](int x, int y, int n) {
        auto v = std::to_string(n);
        label(x, y, v, white, std::min(size, int((ox - 6) / (v.size() * 5))));
    };
    if (oy > 40)
        label(320, oy / 2 - 9, s.state == Session::Title ? "ABA GAMES" : s.info.name, accent, 4);
    else
        label(center, 40, "ABA", accent, 2);
    if (!s.puzzle()) {
        label(center, 154, "SCORE", accent, size);
        number(center, 182, s.displayedScore());
        label(640 - center, 154, "BEST", gold, size);
        number(640 - center, 182, std::max(g.score, s.record));
    } else {
        label(center, 154, "LEVEL", accent, size);
        number(center, 182, std::max(1, g.score));
    }
    if (g.multiplier > 1)
        label(center, 230, "X" + std::to_string(g.multiplier), gold, size);
    if (s.state == Session::Replay)
        label(640 - center, 238, "REPLAY", accent, ox < 90 ? 1 : 2);
    else if (s.state != Session::Playing) {
        box(134, 184, 372, 112, dark);
        box(134, 184, 372, 3, accent);
        box(134, 293, 372, 3, accent);
        label(320, 205,
              s.state == Session::Title   ? s.info.name
              : s.state == Session::Pause ? "PAUSED"
                                          : "GAME OVER",
              white, 6);
        label(320, 259, s.state == Session::Pause ? "START TO RESUME" : "A TO PLAY", gold, 3);
    }
    if (!oy) {
        label(center, 350, "B LEFT", accent, 2);
        label(640 - center, 350, "A RIGHT", accent, 2);
        label(640 - center, 379, "TAP", white, 2);
        if (s.dirty)
            label(center, 410, "SAVE FAILED", gold, 1);
    } else
        label(320, 480 - oy / 2 - 8, s.dirty ? "SAVE FAILED" : s.info.hint, s.dirty ? gold : accent,
              3);
}
