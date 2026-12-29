#pragma once
#include "game.hpp"
#include <algorithm>
#include <cmath>
#include <deque>
#include <string>
#include <vector>

// REFREV, adapted from ABA Games' src/refrev/index.ts and src/ob (MIT).
struct Refrev : Game {
    static constexpr float playerY = 110;
    enum Kind { Napalm, Laser, Wave, Blast, Enemy, Bullet, Bonus, Weapon };
    struct Pattern {
        bool swayY = false, driftX = false;
        int ways = 1, whip = 1;
        float spread = 0, speed = 0;
    } pattern;

    struct Actor {
        Kind kind;
        float x, y, w = 8, h = 8;
        float vx = 0, vy = 0;
        int age = 0, level = 1;
        bool dead = false;
        // Enemy motion and firing parameters are fixed at spawn.
        Pattern fire{};
        float center = 0, amplitude = 0, timer = 0;
        int color = 0;
    };
    // Index iteration preserves creation order, including shots and drops
    // created mid-frame. A deque keeps references valid across spawns.
    std::deque<Actor> actors;
    std::vector<size_t> shots;
    float px = 64, direction = 1, spawn = 60;
    Kind weapon = Napalm;
    int level = 1, label = 0;
    float labelX = 0;

    void changePattern() {
        const float d = difficulty();
        pattern.swayY = rnd(0, 1) < 1 / d;
        pattern.driftX = rnd(0, 1) > 1 / d;
        pattern.ways = int(rnd(1, d));
        pattern.spread = rnd(0, d * 0.31415927f);
        pattern.whip = int(rnd(1, d * 2));
        pattern.speed = rnd(0, d * 0.1f);
    }

    void reset() override {
        shots.clear();
        actors.clear();
        px = 64;
        direction = 1;
        spawn = 60;
        weapon = Napalm;
        level = 1;
        label = 0;
        changePattern();
    }

    Actor& make(Kind k, float x, float y) {
        actors.push_back({k, x, y});
        if (k <= Blast) shots.push_back(actors.size()-1);
        return actors.back();
    }

    void spawnEnemy() {
        const float d = difficulty();
        auto& e = make(Enemy, rnd(16, 112), 0);
        e.fire = pattern;
        e.vy = pattern.swayY ? rnd(0.015f, 0.03f) : rnd(1, d);
        if (pattern.driftX) {
            // ob.Random.getPm() returns a continuous value in [-1, 3].
            e.vx = rnd(0, d - 1);
            e.vx *= rnd(-1, 3) * 0.5f;
        } else {
            e.amplitude = rnd(0, d - 1) * 16;
            e.x = e.center = rnd(16 + e.amplitude, 112 - e.amplitude);
            e.vx = rnd(0.03f, 0.05f);
        }
        e.timer = int(rnd(0, 60));
    }

    void volley(const Actor& e) {
        const auto& p = e.fire;
        const float aim = std::atan2(playerY - e.y, px - e.x);
        for (int i = 0; i < p.ways; ++i) {
            float angle = aim;
            if (p.ways > 1) angle += p.spread * (1 - 2.f * i / (p.ways - 1));
            const float dx = std::cos(angle), dy = std::sin(angle);
            for (int j = 0; j < p.whip; ++j) {
                float speed = 2;
                if (p.whip > 1) speed += 2 * p.speed * (1 - 2.f * j / (p.whip - 1));
                auto& b = make(Bullet, e.x, e.y);
                b.w = b.h = 4;
                b.vx = dx * speed;
                b.vy = dy * speed;
            }
        }
        sound(0);
    }

    void shoot() {
        static constexpr int limit[] = {3, 1, 2};
        int count = 0;
        for (auto s : shots) if (actors[s].kind == weapon) ++count;
        if (count >= limit[weapon]) return;
        auto& s = make(weapon, px, weapon == Laser ? playerY / 2 : playerY);
        s.level = level;
        if (weapon == Wave) {
            s.w = 12 + level * 1.5f;
            s.h = 4;
        }
        sound(0);
    }

    static bool touches(const Actor& a, const Actor& b) {
        return std::abs(a.x - b.x) * 2 < a.w + b.w &&
               std::abs(a.y - b.y) * 2 < a.h + b.h;
    }

    // Only napalm is consumed on impact. Its expanding blast also cancels
    // hostile bullets, each of which becomes a collectible multiplier.
    bool hit(const Actor& target) {
        bool collided = false;
        const auto n = shots.size();
        for (size_t i = 0; i < n; ++i) {
            auto& s = actors[shots[i]];
            if (s.dead || !touches(s, target)) continue;
            collided = true;
            if (s.kind == Napalm) {
                s.dead = true;
                make(Blast, s.x, s.y).level = s.level;
                sound(1);
            }
        }
        return collided;
    }

    void drop(const Actor& a, Kind type) {
        auto& item = make(type, a.x, a.y);
        item.vy = -1;
        if (type == Weapon) item.level = std::min(2, int(rnd(0, 3)));
    }

    void moveItem(Actor& a, const Actor& player) {
        a.vy = (a.vy + 0.02f) * 0.99f;
        // ob.Item.update advances twice and checks collection in between.
        for (int step = 0; step < 2; ++step) {
            a.y += a.vy;
            const float dx = px - a.x, dy = playerY - a.y;
            if (a.timer > 0) {
                const float f = a.timer++ * 0.01f;
                a.x += dx * f;
                a.y += dy * f;
            } else if (dx * dx + dy * dy < 32 * 32) a.timer = 1;
            if (step == 0 && touches(a, player)) {
                if (a.kind == Bonus) ++multiplier;
                else {
                    weapon = Kind(a.level);
                    level = std::min(10, level + 1);
                    labelX = px;
                    label = 60;
                }
                burst(a.x, a.y, 0xaaff33);
                sound(2);
                a.dead = true;
                return;
            }
        }
    }

    static float laserWidth(const Actor& a, int age) {
        return (1 - age / 30.f) * (15 + a.level * 1.8f);
    }

    void update(Actor& a, const Actor& player) {
        switch (a.kind) {
        case Napalm: a.y -= 2; break;
        case Laser:
            a.x = px;
            a.w = a.age < 11 ? laserWidth(a, a.age) : 0;
            a.h = a.age < 11 ? playerY : 0;
            if (a.age == 11)
                for (int i = 0; i < 16; ++i) burst(px, playerY * i / 16, 0x77ff77);
            if (a.age >= 30) a.dead = true;
            break;
        case Wave:
            a.y -= 3;
            a.color = rnd(0, 1) < 0.5f ? 0x77ff77 : 0x007700;
            break;
        case Blast:
            a.w = a.h = (a.age < 30 ? a.age + 1 : 59 - a.age) * (1 + a.level * 0.1f);
            a.color = rnd(0, 1) < 0.5f ? 0x77ff77 : 0x007700;
            if (a.age >= 60) a.dead = true;
            break;
        case Enemy:
            if (a.fire.swayY) a.y = 64 * std::sin((a.age + 1) * a.vy);
            else a.y += a.vy;
            if (a.fire.driftX) a.x += a.vx;
            else a.x = a.center + a.amplitude * std::sin((a.age + 1) * a.vx);
            if (--a.timer <= 0) {
                if (a.y < 50) volley(a);
                a.timer += 60 / difficulty();
            }
            if (hit(a)) {
                if (rnd(0, 1) < 0.12f) drop(a, Weapon);
                add(1, a.x, a.y);
                burst(a.x, a.y, 0xff4949);
                sound(1);
                a.dead = true;
            }
            break;
        case Bullet:
            a.x += a.vx;
            a.y += a.vy;
            if (hit(a)) {
                drop(a, Bonus);
                burst(a.x, a.y, 0xffb255);
                a.dead = true;
            }
            break;
        case Bonus:
        case Weapon:
            a.w = a.h = 10;
            moveItem(a, player);
            break;
        }
        ++a.age;
        if (a.x < -8 || a.x > 136 || a.y > 136 ||
            (a.y < -8 && a.kind != Weapon && a.kind != Bonus)) a.dead = true;
    }

    void tick() override {
        if (label) --label;
        if ((ticks + 1) % 300 == 0) changePattern();
        if (--spawn <= 0) {
            spawnEnemy();
            spawn += 60 / difficulty();
        }
        if (pressed) shoot();
        float speed = held ? 3 : 1;
        px += direction * speed;
        if (px > 112 || px < 16) {
            direction *= -1;
            px += direction * speed * 2;
        }
        const Actor player{Napalm, px, playerY, 5, 5};
        for (const auto& a : actors) {
            if ((a.kind == Enemy || a.kind == Bullet) && touches(a, player)) {
                burst(px, playerY, 0xdeff50);
                end();
                return;
            }
        }
        for (size_t i = 0; i < actors.size(); ++i) {
            if (!actors[i].dead) update(actors[i], player);
        }
        shots.clear();
        actors.erase(std::remove_if(actors.begin(), actors.end(),
            [](const Actor& a) { return a.dead; }), actors.end());
        for (size_t i = 0; i < actors.size(); ++i)
            if (actors[i].kind <= Blast) shots.push_back(i);
    }

    void draw() override {
        for (const auto& a : actors) {
            const float x = a.x, y = a.y;
            switch (a.kind) {
            case Napalm:
                rect(x-1, y-3, 2, 8, 0x00a561);
                rect(x-2, y-3, 4, 5, 0x78ffae);
                break;
            case Laser: {
                float w = laserWidth(a, a.age - 1);
                rect(x-w/2, 0, w, playerY, a.age <= 11 ? 0x77ff77 : 0x007700);
                break;
            }
            case Blast:
                if (a.w > 0) circle(x, y, a.w / 2, a.color);
                break;
            case Wave: rect(x-a.w/2, y-2, a.w, 4, a.color); break;
            case Enemy:
                rect(x-4, y-2, 8, 4, 0xf3344d);
                rect(x-2, y-4, 4, 8, 0xff6a69);
                rect(x-1, y-1, 2, 3, 0x940822);
                break;
            case Bullet:
                rect(x-a.vx-1, y-a.vy-1, 2, 2, 0xf6511f);
                rect(x-2, y-2, 4, 4, 0xff9835);
                rect(x-1, y-1, 2, 2, 0xffeda4);
                break;
            case Bonus:
                rect(x-3, y-1, 6, 2, 0xcaff43);
                rect(x-1, y-3, 2, 6, 0xcaff43);
                break;
            case Weapon:
                rect(x-4, y-4, 8, 8, 0x00824e);
                text(x, y, std::string(1,"NLW"[a.level]));
                break;
            }
        }
        rect(px-4, playerY, 8, 3, 0xa0e91e);
        rect(px-2, playerY-4, 4, 8, 0xe9ff68);
        rect(px-1, playerY-2, 2, 3, 0x457850);
        rect(px-1, playerY+4, 2, 1+ticks%3, 0xff9a37);
        if (label) {
            static const char* names[] = {"NAPALM", "LASER", "WAVE"};
            float y = playerY - 20 * (1 - std::pow(0.9f, 61 - label));
            text(labelX, y-4, names[weapon]);
            text(labelX, y+4, "LV" + std::to_string(level));
        }
    }
};
