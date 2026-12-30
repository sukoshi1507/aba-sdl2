#pragma once
// DARUMATRON, based on ABA Games' src/client/index.ts (2017, MIT).
#include "game.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

struct Darumatron : Game {
    struct Block {
        double y, speed;
        int x, item, color;
        int radius() const { return x == 80 ? 21 : 35; }
    };
    struct Shot {
        int x, dx;
        double y;
        bool fresh;
    };

    // As in the actor pool, oldest (bottom) block moves first. Replacement
    // blocks start 25 pixels above the highest one and fall the same tick.
    std::array<Block, 7> pile;
    std::vector<Shot> shots;
    double floorY, floorSpeed, playerY;
    int playerX, lastSide;

    Block spawn(double y, bool first) {
        int x = 80, item = 0;
        if (!first && rnd(0, 1) < .5f)
            x += rnd(0, 1) < .5f ? -14 : 14;
        if (!first && rnd(0, 1) < .3f) {
            item = x == 80 ? (rnd(0, 1) < .5f ? 40 : 120) : (x < 80 ? 120 : 40);
            // The upstream Item has a 64-pixel outer removal margin.
            if (y < -64)
                item = 0;
        }
        constexpr int colors[] = {0xff515b, 0xffc634, 0xf3ebcb, 0x5bdd80, 0x5494ff};
        return {y, 0, x, item, colors[std::min(4, int(rnd(0, 5)))]};
    }

    void reset() override {
        shots.clear();
        playerX = 40;
        playerY = 120;
        lastSide = 0;
        floorY = 140;
        floorSpeed = 0;
        for (int i = 0; i < 7; ++i)
            pile[i] = spawn(-25 * (i + 1), true);
    }

    void lose() {
        burst(playerX, playerY, 0xffea34);
        multiplier = 1;
        end();
    }

    void moveStack() {
        for (int i = 0; i < 7;) {
            auto &d = pile[i];
            d.y += ++d.speed;
            // Shot contact precedes the wall/stack position correction.
            auto first = std::remove_if(shots.begin(), shots.end(), [&](const Shot &s) {
                return std::abs(d.x - s.x) < d.radius() + 1.5 && std::abs(d.y - s.y) < 11.5;
            });
            if (first != shots.end()) {
                shots.erase(first, shots.end());
                burst(d.x, d.y, d.color);
                sound(1);
                if (d.item)
                    multiplier = 1;
                add(1, d.x, d.y);
                floorSpeed -= .1;
                auto next = spawn(std::min(0., pile.back().y) - 25, false);
                std::move(pile.begin() + i + 1, pile.end(), pile.begin() + i);
                pile.back() = next;
                continue;
            }
            // Every pair of adjacent blocks overlaps on the horizontal axis.
            double limit = i ? pile[i - 1].y - 20 : floorY - 15;
            if (d.y > limit) {
                d.y = limit;
                d.speed = 0;
            }
            ++i;
        }
    }

    void tick() override {
        floorY += floorSpeed;
        floorSpeed *= .99;
        if (floorY < 120) {
            floorY += (120 - floorY) * .1;
            floorSpeed *= .5;
        }
        floorSpeed += .005 * (1 + ticks / 1200.);
        for (auto &s : shots)
            s.x += s.dx;
        shots.erase(std::remove_if(shots.begin(), shots.end(),
                                   [&](const Shot &s) {
                                       return s.x < -8 || s.x >= 168 ||
                                              (std::abs(s.x - 80) < 51.5 &&
                                               std::abs(s.y - floorY) < 6.5);
                                   }),
                    shots.end());
        // Items resolve before the player, who tests the previous position
        // before switching sides. Escaping after contact would be too late.
        for (auto &d : pile) {
            if (d.item == playerX && std::abs(d.y - playerY) < 15) {
                multiplier = std::min(100, multiplier + 10);
                burst(d.item, d.y, 0xaeff41);
                d.item = 0;
                sound(2);
            }
        }
        for (auto &d : pile) {
            if (std::abs(d.x - playerX) < d.radius() + 10 && std::abs(d.y - playerY) < 20)
                return lose();
        }
        int side = int(right || held) - int(left || b);
        bool fire = side && side != lastSide && ticks != 0;
        lastSide = side;
        if (fire) {
            playerX = side < 0 ? 40 : 120;
            shots.push_back({playerX, -10 * side, playerY, true});
            sound(0);
        }
        playerY = floorY - 15;
        if (playerY > 152)
            return lose();
        moveStack();
        // A newly created shot moves after the enemies on its first tick.
        if (!shots.empty() && shots.back().fresh) {
            shots.back().x += shots.back().dx;
            shots.back().fresh = false;
        }
        if (ticks % 17 == 0)
            multiplier = std::max(1, multiplier - 1 - multiplier / 20);
    }

    static void block(const Block &d) {
        if (d.y < -10 || d.y > 170)
            return;
        int y = int(std::round(d.y)), w = d.radius(), x = d.x - w;
        int shade = (d.color >> 1) & 0x7f7f7f;
        rect(x + 3, y - 10, 2 * w - 6, 19, shade);
        rect(x, y - 7, 2 * w, 13, shade);
        rect(x + 2, y - 5, 2 * w - 4, 10, d.color);
        rect(x + 5, y - 8, 2 * w - 10, 2, d.color);
        for (int sign : {-1, 1}) {
            int eye = d.x + 6 * sign;
            rect(eye - 4, y - 4, 8, 7, 0xfff5e1);
            rect(eye - 2, y - 2, 4, 4, 0x23152f);
            rect(eye - 3 + sign, y - 5, 6, 2, 0x341e39);
            for (int i = 14; i < w - 2; i += 5)
                rect(d.x + sign * i - 1, y - 2, 2, 5, shade);
        }
        rect(d.x - 4, y + 4, 8, 2, 0x341e39);
        if (d.item) {
            int x = d.item;
            rect(x - 3, y - 6, 6, 12, 0x319849);
            rect(x - 6, y - 3, 12, 6, 0x319849);
            rect(x - 4, y - 4, 8, 8, 0xabff43);
            rect(x - 2, y - 2, 4, 4, 0xf6ffdb);
        }
    }

    void draw() override {
        for (int i = 1; i <= 50; ++i) {
            int y = (i * i * 13 + ticks * (2 + i * 19 % 29) / 10) % 160;
            rect(i * 73 % 160, y, 1, 1, i % 3 ? 0x4871ac : 0xe9aefe);
        }
        int fy = int(std::round(floorY));
        rect(30, fy - 5, 100, 10, 0x573497);
        rect(30, fy - 5, 100, 2, 0xd5abff);
        for (int i = 0; i < 10; ++i)
            rect(31 + i * 10, fy - 2, 8, 4, 0xa264ee);
        for (auto &d : pile)
            block(d);
        int x = playerX, y = int(std::round(playerY));
        rect(x - 4, y - 8, 8, 14, 0xe7ee39);
        rect(x - 7, y - 4, 14, 8, 0xffb032);
        rect(x - 4, y - 4, 8, 5, 0x21214b);
        rect(x - 2, y - 4, 4, 2, 0x6bfaff);
        for (int off : {-8, 4}) {
            rect(x + off, y - 2, 4, 10, 0xffec53);
            rect(x + off, y + 6, 4, 2, 0xff7c32);
        }
        for (auto &s : shots) {
            rect(s.x - (s.dx > 0 ? 10 : 0), s.y - 1, 10, 2, 0x208575);
            rect(s.x - 3, s.y - 2, 7, 4, 0x73ffd3);
            rect(s.x - 2, s.y - 1, 5, 2, 0xffffff);
        }
    }
};
