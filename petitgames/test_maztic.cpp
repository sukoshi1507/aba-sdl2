#include "maztic.hpp"
#include <cassert>
#include <cstdio>

void rect(float x, float y, float w, float h, int) {
    assert(x >= 0 && y >= 0 && x + w <= 126 && y + h <= 126);
}
void glyph(float x, float y, char, int) { rect(x, y, 5, 5, 0); }
void text(float x, float y, const std::string &, int) { rect(x, y, 1, 1, 0); }

int main() {
    Maztic game;
    game.reset();
    for (int n = 1; n <= 51; n++) {
        assert(game.score == n);
        for (int i = 0; i < 60; i++)
            game.advance(false);
        assert(game.candidates == 60 && game.time > 0 && game.board.count > 0);
        if (n == 1) {
            assert(game.level.steps == 7 && game.board.grid[1][2] == 'G');
            game.advance(true);
            assert(game.board.grid[1][3] == '-');
            for (int i = 1; i < 30; i++)
                game.advance(true);
            assert(game.board.grid[1][3] == '|' && game.time == 139);
            for (int i = 0; i < 179; i++)
                game.advance(false);
            assert(game.time == 140 && !game.won);
        }
        // Each solution is a sequence of switch presses halfway through a
        // move. Play them through the controller API, not the solver.
        int duration = game.time;
        for (int i = 0; i < duration; i++) {
            game.advance(i % 20 == 10 && game.level.solution[i / 20]);
            if (i % 20 == 0)
                game.draw();
        }
        assert(game.won);
        for (int i = 0; i < 40; i++)
            game.advance(false);
        if (n == 50) {
            assert(game.solved);
            game.advance(true);
        }
        assert(game.score == n + 1);
    }
    game.record = 21;
    game.reset();
    for (int i = 0; i < 60; i++)
        game.advance(false);
    assert(game.score == 21 && game.board.count == 3 && game.level.steps == 13);
    puts("MAZTIC 1-51, retry, milestone and resume OK");
}
