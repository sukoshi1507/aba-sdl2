#pragma once
#include "game.hpp"

// One Button for All, src/ropes and JumpOnWall.
struct Ropes : Game {
    static constexpr float pi = 3.141592654f;
    struct Rope {
        float radius, speed, angle = pi / 2;
        int age = 0, removing = 0;
        float y() const { return 120 - radius + radius * std::sin(angle); }
        float width() const { return 4 + 3 * std::cos(angle) + 10 * std::sin(removing * .3f); }
        bool danger() const { return angle > pi * .4f && angle < pi * .5f; }
    };
    std::vector<Rope> ropes;
    float y = 64, v = 0;
    bool ground = false, last = false, passed = false;
    int points = 0;
    void reset() override {
        ropes.clear();
        y = 64;
        v = 0;
        points = 0;
        ground = last = passed = false;
    }
    void tick() override {
        if (ground) {
            if (last)
                ++points;
            else {
                add(points, 64, y - 12);
                if (passed) {
                    passed = false;
                    ++multiplier;
                }
                points = 0;
            }
        }
        last = ground;
        y += v;
        ground = y > 117.5f;
        if (ground) {
            y = 117.5f;
            v = pressed ? -5 : 1;
            if (pressed) {
                sound(3);
                burst(64, 119, 0xffdb58);
            }
        } else
            v += ((held ? 1 : 10) - v) * .04f;
        if (ropes.empty() || rnd(0, 1) < .005f)
            ropes.push_back({rnd(45, 55), rnd(.05f, .1f * difficulty())});
        for (auto &r : ropes) {
            r.angle = std::fmod(r.angle + r.speed, 2 * pi);
            if (r.danger()) {
                passed = true;
                if (std::abs(y - r.y()) < 4)
                    end();
                if (r.age > 180)
                    r.removing = 1;
            }
            if (r.removing)
                ++r.removing;
            ++r.age;
        }
        ropes.erase(
            std::remove_if(ropes.begin(), ropes.end(), [](auto &r) { return r.width() <= 0; }),
            ropes.end());
    }
    void draw() override {
        for (int x = 0; x < 128; x += 8) {
            rect(x, 120, 8, 8, 0x443680);
            rect(x, 120, 7, 1, 0xc0adff);
            rect(x + 1, 122, 6, 5, 0x7562c4);
            rect(x + 2, 123, 4, 3, 0x5842a4);
        }
        for (bool front : {false, true}) {
            for (auto &r : ropes) {
                if (front == (r.angle > pi / 2 && r.angle < 1.5f * pi))
                    continue;
                rect(0, r.y() - r.width() / 2, 128, std::round(r.width()),
                     r.danger() ? 0xff263c : 0xf4f8ff);
            }
            if (!front) {
                rect(61, y - 2, 6, 4, 0xffb52e);
                rect(62, y - 3, 4, 4, 0xffed75);
                for (int x : {61, 65}) {
                    rect(x, y + 2, 2, 1, 0xff9745);
                    rect(x + 1, y - 1, 1, 1, 0x211631);
                }
                text(64, y - 10, std::to_string(points));
            }
        }
    }
};
