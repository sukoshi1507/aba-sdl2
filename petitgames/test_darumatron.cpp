#include "darumatron.hpp"
#include <cassert>
#include <cstdio>

void rect(float, float, float w, float h, int) { assert(w > 0 && h > 0); }

static Darumatron settled() {
    Darumatron d;
    d.reset();
    for (int i = 0; i < 30; i++)
        d.advance(false);
    assert(d.pile[0].y == d.floorY - 15);
    assert(d.pile[6].y == d.floorY - 135);
    return d;
}

int main() {
    auto d = settled();
    d.advance(true);
    assert(d.playerX == 120 && d.shots.size() == 1 && d.shots[0].x == 110);
    d.advance(true);
    assert(d.shots.empty() && d.score == 1);
    assert(d.pile.back().y <= -24);
    d.advance(false);
    d.left = true;
    d.advance(false);
    assert(d.playerX == 40 && d.shots.size() == 1 && d.shots[0].x == 50);

    d = settled();
    d.pile[0].x = 66;
    d.right = true;
    d.advance(false);
    assert(d.over && d.multiplier == 1);
    d = settled();
    d.pile[0].x = 94;
    d.right = true;
    d.advance(false);
    assert(!d.over && d.playerX == 120 && d.score == 1 && d.shots.empty());

    d = settled();
    d.multiplier = 96;
    d.pile[0].item = 40;
    d.b = true;
    d.advance(false);
    assert(d.multiplier == 100 && !d.pile[0].item);
    d.advance(false);
    assert(d.score == 100);
    d = settled();
    d.multiplier = 96;
    d.pile[0].item = 120;
    d.b = true;
    d.advance(false);
    d.advance(false);
    assert(d.multiplier == 1 && d.score == 1);
    d = settled();
    d.multiplier = 20;
    while (d.ticks <= 34)
        d.advance(false);
    assert(d.multiplier == 18);
    while (!d.over && d.ticks < 500)
        d.advance(false);
    assert(d.over && d.playerY > 152);
    int best = 0, longest = 0;
    for (int seed = 1; seed <= 250; seed++) {
        Darumatron run;
        run.random.seed(seed);
        run.reset();
        for (int i = 0; i < 5000 && !run.over; i++) {
            int side = 0;
            if (i % 10 == 0 && run.pile[0].speed == 0) {
                auto &next = run.pile[1];
                side =
                    next.x == 80 ? (next.item ? next.item : run.playerX) : (next.x < 80 ? 120 : 40);
            }
            run.left = side == 40;
            run.right = side == 120;
            run.advance(false);
            run.draw();
            assert(run.multiplier >= 1 && run.multiplier <= 100);
            assert(run.shots.size() < 20);
            for (int j = 1; j < 7; j++)
                assert(run.pile[j - 1].y - run.pile[j].y > 19.999);
        }
        best = std::max(best, run.score);
        longest = std::max(longest, run.ticks);
    }
    printf("DARUMATRON 250 simulations, best %d points, %d ticks\n", best, longest);
}
