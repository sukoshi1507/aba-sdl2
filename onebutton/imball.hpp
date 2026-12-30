#pragma once
// IMBALL, adapted from ABA Games' one-button-for-all (MIT, see LICENSE.txt).
#include "game.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

struct Imball : Game {
    struct Tile {
        double x, y;
        bool brick;
        int halfWidth() const { return brick ? 8 : 4; }
    };
    std::vector<Tile> tiles;
    double x, y, vx, vy, paddle, step, gap;
    bool fast;
    static constexpr double pi = 3.141592653589793;

    void launch(double angle, double speed) {
        vx = std::cos(angle) * speed;
        vy = std::sin(angle) * speed;
    }

    void reset() override {
        tiles.clear();
        // Preserve the one-pixel offset of the ceiling and the collision order.
        for (int i = 0; i < 14; ++i) tiles.push_back({13.0 + 8*i, 4, false});
        for (int i = 0; i < 16; ++i) {
            tiles.push_back({4, 4.0 + 8*i, false});
            tiles.push_back({124, 4.0 + 8*i, false});
        }
        paddle = x = y = 64;
        step = 1;
        gap = 0;
        fast = false;
        // Adjacent minstd_rand seeds have nearly identical first samples.
        random.discard(2);
        launch(rnd(-3*pi/8, -pi/4), 0.33);
    }

    void bouncePaddle() {
        const double offset = x - paddle;
        if (std::abs(offset) >= 20 || std::abs(y - 120) >= 8) return;
        y = 112;
        if (std::abs(offset) < 8) {
            vy = -vy;
        } else {
            const double angle = pi/16 + (std::abs(offset) - 8)*pi/32;
            launch(-pi/2 + std::copysign(angle, offset), std::hypot(vx, vy));
        }
        sound(4);
        multiplier = 1;
    }

    void moveBall() {
        const double prevX = x, prevY = y;
        x += (vx *= 1.0003);
        y += (vy *= 1.0003);

        // ReflectByWall chooses just one contact, using the previous centre
        // both to break overlaps and to decide which face was hit.
        auto hit = tiles.end();
        double nearest = 999 * 999;
        for (auto it = tiles.begin(); it != tiles.end(); ++it) {
            if (std::abs(x - it->x) >= it->halfWidth() + 4 ||
                std::abs(y - it->y) >= 8) continue;
            const double dx = prevX - it->x, dy = prevY - it->y;
            const double dist = dx*dx + dy*dy;
            if (dist < nearest) {
                hit = it;
                nearest = dist;
            }
        }
        if (hit == tiles.end()) return;
        const double angle = std::atan2(prevY - hit->y, prevX - hit->x);
        const double corner = std::atan2(4, hit->halfWidth());
        if (angle > pi - corner || angle <= -pi + corner) {
            x = hit->x - hit->halfWidth() - 4;
            vx = -vx;
        } else if (angle > corner) {
            y = hit->y + 8;
            vy = -vy;
        } else if (angle > -corner) {
            x = hit->x + hit->halfWidth() + 4;
            vx = -vx;
        } else {
            y = hit->y - 8;
            vy = -vy;
        }
        if (hit->brick) {
            burst(hit->x, hit->y, 0x31eded);
            sound(2);
            add(1, hit->x, hit->y);
            ++multiplier;
            tiles.erase(hit);
        }
    }

    void tick() override {
        double deepest = 0;
        for (const auto& t : tiles)
            if (t.brick) deepest = std::max(deepest, t.y);
        const double speed = deepest > 50 ? (1 + difficulty()) * .03
                                          : (60 - deepest) * .01;
        gap -= speed;
        if (gap <= 0) {
            tiles.push_back({rnd(16, 112), 0, true});
            gap += 10;
        }

        if (held != fast) {
            fast = held;
            vx *= fast ? 4 : .25;
            vy *= fast ? 4 : .25;
        }
        if (pressed) vx = -vx;
        bouncePaddle();
        if (y > 128) {
            burst(x, y, 0xcdf231);
            sound(1);
            end();
            return;
        }
        moveBall();

        if (paddle <= 24 || paddle >= 104) {
            paddle = paddle <= 24 ? 25 : 103;
            step = -step;
        }
        for (auto& t : tiles) {
            if (!t.brick) continue;
            if (std::abs(paddle - t.x) < 24 && std::abs(120 - t.y) < 8) {
                burst(paddle, 120, 0x59ef31);
                sound(1);
                end();
                return;
            }
            t.y += speed;
        }
        paddle += step;
        tiles.erase(std::remove_if(tiles.begin(), tiles.end(),
            [](const Tile& t) { return t.y > 136; }), tiles.end());
    }

    // Mirror the original 2x pixel patterns with a simple three-tone shade.
    static void tile(int left, int top, int width, int dark, int mid, int glow) {
        rect(left, top, width, 8, dark);
        rect(left, top + 2, width, 5, mid);
        if (width == 8) {
            rect(left + 2, top + 3, 4, 2, glow);
            rect(left + 3, top + 2, 2, 4, glow);
        } else if (width == 16) {
            for (int i : {2, 9}) {
                rect(left + i, top + 2, 5, 4, glow);
                rect(left + i + 1, top + 3, 3, 2, mid);
            }
        } else {
            rect(left + 6, top + 2, 20, 4, glow);
            for (int i : {9, 12, 18, 21}) rect(left + i, top + 3, 2, 2, mid);
        }
    }

    void draw() override {
        for (int i = 2; i < 128; i += 16) {
            for (int j = 2; j < 128; j += 16) {
                rect(i, j, 12, 12, 0x150934);
                rect(i, j + 3, 12, 7, 0x1e0e48);
                rect(i + 3, j + 5, 6, 2, 0x321876);
                rect(i + 5, j + 3, 2, 6, 0x321876);
            }
        }
        for (const auto& t : tiles) {
            if (t.brick)
                tile(int(t.x)-8, int(t.y)-4, 16, 0x105454, 0x1c9090, 0x31eded);
            else
                tile(int(t.x)-4, int(t.y)-4, 8, 0x201255, 0x341e91, 0x5730ef);
        }
        tile(int(paddle)-16, 116, 32, 0x1b4e10, 0x358e1e, 0x59ef31);
        rect(int(x)-2, int(y)-4, 4, 8, 0x71861b);
        rect(int(x)-4, int(y)-2, 8, 4, 0x71861b);
        rect(int(x)-2, int(y)-2, 4, 4, 0xcdf231);
    }
};
