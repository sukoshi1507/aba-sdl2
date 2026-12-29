// INVORB, adapted from one-button-for-all (c) 2016 ABA Games, MIT.
#pragma once
#include "game.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

struct Invorb : Game {
    static constexpr double halfPi = 1.5707963267948966;
    struct Body {
        double x, y, vx, vy;
        bool shot;
        double angle = 0;
        bool entered = false, spent = false;
    };

    // Preserve actor insertion order: gravity and collisions see already moved
    // actors at their new positions and the rest at their previous positions.
    std::vector<Body> bodies;
    double phase, px, py;
    int wave;

    void reset() override {
        bodies.clear();
        bodies.reserve(20);
        phase = -halfPi;
        px = py = 64;
        wave = 1;
    }

    void spawnWave() {
        for (int i = 0; i < wave; ++i) {
            bool upper = rnd(0, 1) < 0.5;
            double x = rnd(32, 96);
            // Upstream getPm() returns get(2)*2-1, not just a random sign.
            double vx = rnd(0.1f, 0.3f);
            vx *= rnd(-1, 3);
            Body b{x, upper ? -8.0 : 136.0, vx,
                   rnd(0, 0.1f) * (upper ? 1 : -1), false};
            if (rnd(0, 1) < 0.5) {
                std::swap(b.x, b.y);
                std::swap(b.vx, b.vy);
            }
            bodies.push_back(b);
        }
        wave = std::min(wave + 1, 16);
    }

    static void attract(Body& b, double x, double y, double mass) {
        double dx = x - b.x, dy = y - b.y;
        double d = std::sqrt(dx * dx + dy * dy);
        // HaveGravity wraps distances into [1,999), including close passes.
        double r = d < 1 ? d + 998 : d;
        double acceleration = mass / (r * r);
        if (d == 0) {
            b.vx += acceleration;
        } else {
            b.vx += acceleration * dx / d;
            b.vy += acceleration * dy / d;
        }
    }

    static bool inside(const Body& b, int pad) {
        return b.x >= -pad && b.y >= -pad && b.x <= 128 + pad && b.y <= 128 + pad;
    }

    void tick() override {
        int shots = 0;
        for (const Body& b : bodies) shots += b.shot;
        if (int(bodies.size()) == shots) spawnWave();

        // MoveSin updates after firing, before the player's collision check.
        if (pressed && shots < 3) {
            bodies.push_back({px, py, std::cos(phase), std::sin(phase), true, phase});
            sound(0);
        }
        phase += held ? 0.1 : 0.02;
        px = 64 + 15 * std::cos(phase);
        py = 64 + 15 * std::sin(phase);
        for (const Body& b : bodies) {
            if (!b.shot && std::abs(b.x - px) < 5.5 && std::abs(b.y - py) < 5.5) {
                burst(px, py, 0xdfff50);
                end();
                return;
            }
        }

        for (auto it = bodies.begin(); it != bodies.end();) {
            Body& b = *it;
            if (!b.spent) {
                if (!b.shot) b.angle = std::atan2(b.vy, b.vx);
                b.x += b.vx;
                b.y += b.vy;
                b.entered |= inside(b, 8);
                b.spent = !inside(b, b.entered ? 8 : 64);
                attract(b, 64, 64, 3 * difficulty());
                for (Body& other : bodies) {
                    if (&b == &other) continue;
                    attract(b, other.x, other.y, 0.1);
                    if (!b.shot && other.shot && std::abs(other.x - b.x) < 8 &&
                        std::abs(other.y - b.y) < 8) {
                        if (!b.spent) {
                            add(int(std::hypot(b.x - 64, b.y - 64)), b.x, b.y);
                            sound(1);
                            burst(b.x, b.y, 0xff5448);
                        }
                        b.spent = other.spent = true;
                    }
                }
            }
            if (b.spent) it = bodies.erase(it);
            else ++it;
        }
    }

    // Local pixel masks rotated in 16 steps like the original pag sprites.
    static void ship(double x, double y, double angle, bool player) {
        double a = std::round(angle * 4 / halfPi) * halfPi / 4;
        double c = std::cos(a), s = std::sin(a);
        for (int j = -4; j <= 4; ++j) {
            for (int i = -4; i <= 4; ++i) {
                int u = int(std::round(i * c + j * s));
                int v = int(std::round(std::abs(j * c - i * s)));
                if (u < -3 || u > 3 || v > 3) continue;
                if (v >= 2 && (player ? (u == -1 || u == 0 || u >= 2) : std::abs(u) > 1)) continue;
                if (player && v < 2 && u < -1) continue;
                int color = player ? 0xc3ee30 : 0xf23a42;
                if (v == 0 && u >= 0) color = player ? 0xffffe0 : 0xffc798;
                else if (u < 0) color = player ? 0x65942d : 0xa2254a;
                rect(std::round(x) + i, std::round(y) + j, 1, 1, color);
            }
        }
    }

    void draw() override {
        circle(64, 64, 5, 0x7777ff);
        ship(px, py, phase, true);
        for (const Body& b : bodies) {
            if (b.spent) continue;
            if (b.shot) {
                double c = std::cos(b.angle), s = std::sin(b.angle);
                for (int i = -2; i <= 2; ++i)
                    rect(b.x + i*c - 1, b.y + i*s - 1, 2, 2, i < 1 ? 0x40f090 : 0xbaffd8);
            } else {
                ship(b.x, b.y, b.angle, false);
            }
        }
    }
};
