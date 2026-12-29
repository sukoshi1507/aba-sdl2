#pragma once
// SINE CIRCUS, ABA Games (2019), MIT. Adapted from petit-game-lib/src/sinecircus/main.ts.
#include "game.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

struct Sinecircus : Game {
    static constexpr double pi = 3.14159265358979323846;
    static constexpr double interval = pi / 12;
    static constexpr int white = 0xeeeeee, red = 0xe91e63, purple = 0x9c27b0;
    static constexpr int green = 0x265728, blue = 0x1f285a, cyan = 0x03a9f4;

    struct Flame {
        double x, y;
    };
    struct Award {
        double x, y, vy;
        int value, life;
    };
    std::vector<Flame> flames;
    std::vector<Award> bonuses;
    std::array<int, 30> skyline{};
    double scroll, velocity, spacing, width, angle, drawAngle, angularSpeed;
    double x, y, fallX, fallY, fallSpeed, animation;
    bool falling, stride, alternate;

    void spawnFire() {
        spacing -= velocity;
        if (spacing >= 0)
            return;
        spacing += rnd(80, 120);
        int height = rnd(0, 1) < .5f ? 2 : 3;
        double start = rnd(15, 90 - height * 5);
        for (int i = 0; i < height; ++i)
            flames.push_back({180, start + i * 5});
    }

    void reset() override {
        flames.clear();
        bonuses.clear();
        for (int &c : skyline)
            c = int(rnd(0, 5));
        score = 0;
        scroll = spacing = animation = 0;
        falling = stride = alternate = false;
        width = 3;
        velocity = .3;
        angularSpeed = .03;
        angle = drawAngle = .2;
        x = 15 + std::cos(angle) * 2;
        y = 45 + std::sin(angle) * 30;
        spawnFire();
    }

    void tick() override {
        scroll -= velocity / 2;
        while (scroll <= -6) {
            scroll += 6;
            std::rotate(skyline.begin(), skyline.begin() + 1, skyline.end());
            skyline.back() = int(rnd(0, 5));
            alternate = !alternate;
        }
        if (!falling)
            width = std::clamp(width + (int(right) - int(left)) * .3, 1., 5.);
        drawAngle = angle;
        double slope = std::cos(angle);
        x = 15 + slope * 2;
        y = 45 + std::sin(angle) * 30;
        if (falling) {
            ++fallX;
            fallY += fallSpeed;
            fallSpeed += .2;
            if (fallX >= 50)
                end();
        }

        double acceleration = slope * .004 / width;
        if (width == 1 && acceleration < 0)
            acceleration *= 2;
        angularSpeed = std::clamp(angularSpeed + acceleration, .03, 1.);
        const double step = angularSpeed * (1 + std::sqrt(score * .0008));
        velocity = step * width * 3.8;
        angle = std::fmod(angle + step, 2 * pi);
        if (!falling) {
            animation -= step * 3;
            if (animation < 0) {
                ++animation;
                stride = !stride;
                sound(4);
            }
            if (drawAngle < 1.5 * pi && angle >= 1.5 * pi) {
                int gain = int((step - .03) * 200 + 1);
                score += gain;
                bonuses.push_back({x - 10, y, -1, gain, 41});
                sound(2);
            }
            // The player tests the positions from the preceding frame before fire moves.
            for (const Flame &f : flames) {
                double dx = f.x - x, dy = f.y - y;
                if (dx * dx + dy * dy < 16) {
                    falling = true;
                    fallX = x;
                    fallY = y;
                    fallSpeed = -3;
                    sound(1);
                    break;
                }
            }
        }
        for (Flame &f : flames)
            f.x -= velocity;
        flames.erase(
            std::remove_if(flames.begin(), flames.end(), [](const Flame &f) { return f.x < -6; }),
            flames.end());
        for (Award &a : bonuses) {
            a.y += a.vy;
            a.vy *= .9;
            --a.life;
        }
        bonuses.erase(std::remove_if(bonuses.begin(), bonuses.end(),
                                     [](const Award &a) { return a.life < 0; }),
                      bonuses.end());
        spawnFire();
    }

    void background() const {
        rect(0, 0, 174, 18, blue);
        rect(0, 18, 174, 72, green);
        for (double row = 18, gap = 5; row < 90; row += gap, gap *= 1.5)
            rect(0, int(row), 174, 1, blue);
        for (int i = 0; i < 30; ++i) {
            int px = int(std::floor(scroll)) + 6 * i;
            if (skyline[i] >= 2)
                rect(px + (skyline[i] == 2 ? 2 : 0), 9, skyline[i] == 2 ? 3 : 6, 3, purple);
            for (int row = 0; row < 6; ++row)
                rect(px + (((i & 1) != alternate) ? row : 0), 12 + row, 6 - row, 1, red);
        }
    }

    void draw() override {
        background();
        // One period is exactly 24 samples. The dots use the original 6x6 font baseline.
        static const auto wave = [] {
            std::array<int, 24> points{};
            for (int i = 0; i < 24; ++i)
                points[i] = int(std::floor(std::sin(i * interval) * 30 + 52 + 1e-10));
            return points;
        }();
        int phase = int(drawAngle / interval) + 24 - 20;
        double px = 15 - (std::fmod(drawAngle, interval) / interval + 20) * width;
        for (int i = 0; i < 200 && px < 174; ++i, px += width)
            if (px >= 0)
                rect(int(px), wave[(phase + i) % 24], 1, 1, white);

        // Top-to-bottom six-pixel masks for the two frames of the acrobat.
        static constexpr int poses[2][6] = {{0, 14, 53, 30, 18, 51}, {14, 53, 30, 12, 18, 18}};
        int ax = int(std::floor(falling ? fallX : x)) - 3;
        int ay = int(std::floor(falling ? fallY : y)) - 3;
        for (int j = 0; j < 6; ++j)
            for (int i = 0; i < 6; ++i)
                if (poses[!falling && stride][j] & (32 >> i))
                    rect(ax + i, ay + (falling ? 5 - j : j), 1, 1, white);
        int cx = int(x), cy = int(y) + 5;
        rect(cx - 1, cy - 2, 2, 4, cyan);
        rect(cx - 2, cy - 1, 4, 2, cyan);
        for (const Flame &f : flames) {
            int fx = int(std::floor(f.x)), fy = int(f.y);
            rect(fx, fy - 2, 1, 1, red);
            rect(fx - 1, fy - 1, 3, 2, red);
            rect(fx - 2, fy + 1, 5, 2, red);
            rect(fx, fy + 1, 1, 2, 0xffeb3b);
        }
        for (const Award &a : bonuses) {
            std::string label = "+" + std::to_string(a.value);
            text(a.x + label.size() * 2.5, a.y + 3, label, white);
        }
    }
};
