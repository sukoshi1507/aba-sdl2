#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

void rect(float x, float y, float w, float h, int rgb);
void circle(float x, float y, float radius, int rgb);
void glyph(float x, float y, char c, int rgb);
void text(float x, float y, const std::string &s, int rgb = 0xffffff);

struct Game {
    int record = 0;
    bool left = false, right = false, up = false, down = false, b = false;
    int ticks = 0, score = 0, multiplier = 1, cue = -1;
    bool held = false, pressed = false, released = false, over = false;
    std::minstd_rand random{1};
    virtual ~Game() = default;
    virtual void reset() = 0;
    virtual void tick() = 0;
    virtual void draw() = 0;
    float difficulty() const { return 1 + ticks * .001f; }
    float rnd(float lo, float hi) {
        return lo + (hi - lo) * std::generate_canonical<float, 24>(random);
    }
    void sound(int id) { cue = id; }
    void end() { over = true; }
    struct Spark {
        float x, y, vx, vy;
        int life, color;
    };
    struct Award {
        float x, y;
        int value, life;
    };
    std::vector<Spark> sparks;
    std::vector<Award> awards;
    void burst(float x, float y, int color) {
        if (sparks.size() >= 256)
            return;
        for (int i = 0; i < 8; i++) {
            float a = i * .78539816f + ticks * .31f;
            sparks.push_back({x, y, std::cos(a), std::sin(a), 12 + i, color});
        }
    }
    void add(int points, float x, float y) {
        int value = points * multiplier;
        score += value;
        if (value > 0 && awards.size() < 16)
            awards.push_back({x, y, value, 30});
    }
    void advance(bool action) {
        pressed = action && !held;
        released = !action && held;
        held = action;
        cue = -1;
        for (auto &s : sparks) {
            s.x += s.vx;
            s.y += s.vy;
        }
        for (auto &a : awards)
            a.y -= .35f;
        auto age = [](auto &v) {
            v.erase(std::remove_if(v.begin(), v.end(), [](auto &p) { return --p.life <= 0; }),
                    v.end());
        };
        age(sparks);
        age(awards);
        tick();
        ++ticks;
    }
};
