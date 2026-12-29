#pragma once
#include "game.hpp"
// ABA Games, petit-game-lib/src/skizone/main.ts (MIT).
struct Skizone : Game {
    struct Gate {
        int x;
        double y;
    };
    std::vector<Gate> gates;
    double x = 11, y = 2, walk = 0, bonus = 1;
    int gain = 0;
    bool mirror = false, step = false;
    void reset() override {
        gates.clear();
        x = 11;
        y = 2;
        walk = 0;
        bonus = 1;
        gain = 0;
        mirror = step = false;
    }
    void tick() override {
        double speed = .2 + std::sqrt(double(score)) * .001;
        if (rnd(0, 1) < .03 * std::sqrt(5 * speed)) {
            gates.push_back({int(rnd(0, 15)), 21});
            sound(4);
        }
        for (auto &gate : gates)
            gate.y -= speed;
        gates.erase(
            std::remove_if(gates.begin(), gates.end(), [](auto &gate) { return gate.y < 0; }),
            gates.end());
        int dx = right - left, dy = down - up;
        double d = dx && dy ? speed / std::sqrt(2.) : speed;
        x = std::clamp(x + dx * d, 0., 20.);
        y = std::clamp(y + dy * d, 0., 20.);
        if (dx)
            mirror = dx < 0;
        walk -= dx || dy ? speed * 3 : speed;
        if (walk < 0) {
            walk += 10;
            step = !step;
            sound(0);
        }
        gain = 0;
        // The last gate drawn owns the terminal cell, including overlapping gates.
        for (auto it = gates.rbegin(); it != gates.rend(); ++it) {
            int offset = int(x) - it->x;
            if (int(it->y) != int(y) || offset < 0 || offset > 6)
                continue;
            if (offset == 0 || offset == 6) {
                end();
                return;
            }
            gain = int(bonus);
            score += gain;
            bonus += 1 + score * .001;
            sound(2);
            return;
        }
        bonus = std::clamp(bonus * .5, 1., 99999.);
    }
    void draw() override {
        for (auto &gate : gates)
            for (int i = 0; i < 7; i++) {
                int gx = (gate.x + i) * 6, gy = int(gate.y) * 6;
                rect(gx, gy, 6, 6, 0x000000);
                bool post = i == 0 || i == 6;
                glyph(gx, gy, post ? 'I' : '-', post ? 0x9c27b0 : 0x03a9f4);
            }
        int px = int(x) * 6, py = int(y) * 6;
        rect(px, py, 6, 6, 0);
        if (over) {
            glyph(px, py, 'X', 0xe91e63);
            return;
        }
        constexpr int sprites[2][6] = {{28, 43, 30, 18, 51, 0}, {28, 43, 30, 12, 18, 18}};
        for (int j = 0; j < 6; j++)
            for (int i = 0; i < 6; i++)
                if (sprites[step][j] & (1 << i))
                    rect(px + (mirror ? 5 - i : i), py + j, 1, 1, 0xeeeeee);
        if (gain)
            text(std::clamp(px + 6, 10, 115), py - 4, "+" + std::to_string(gain), 0xffeb3b);
    }
};
