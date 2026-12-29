#pragma once
// MAZTIC, ABA Games, petit-game-lib/src/maztic/main.ts and pgl/random.ts (MIT).
#include "game.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

struct Maztic : Game {
    static constexpr int side = 15, stepFrames = 20, moveFrames = 10;
    static constexpr int dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1};
    // Level seeds and the order in which the generator consumes them are part
    // of the save format. The same level number must always give the same grid.
    struct Random {
        uint32_t x = 123456789, y = 362436069, z = 521288629, w;
        explicit Random(uint32_t level = 1) : w(level * 12u) {
            for (int i = 0; i < 32; ++i)
                next();
        }
        uint32_t next() {
            uint32_t t = x ^ (x << 11);
            x = y;
            y = z;
            z = w;
            return w = (w ^ (w >> 19)) ^ (t ^ (t >> 8));
        }
        int pick(uint32_t n) { return next() % n; }
        double unit() { return next() / 4294967295.0; }
    } rng;

    struct Ball {
        int x = 0, y = 0, dir = 0;
        void move() {
            x += dx[dir];
            y += dy[dir];
        }
    };
    using Grid = std::array<std::array<char, side>, side>;
    struct Board {
        Grid grid{};
        std::array<Ball, 5> balls{};
        int count = 0;
        char at(int x, int y, const Ball &self) const {
            if (x < 0 || y < 0 || x >= side || y >= side)
                return 'w';
            // Collision replaces the cell's symbol but preserves terminal rotation.
            // A rotated tile never matches the unrotated ball symbol.
            char tile = grid[y][x];
            bool rotated = tile == '-' || tile == 'n' || tile == 'z';
            for (int i = 0; i < count; ++i)
                if (&balls[i] != &self && balls[i].x == x && balls[i].y == y)
                    return rotated ? ' ' : 'b';
            return grid[y][x];
        }
        bool success() const {
            for (int i = 0; i < count; ++i)
                if (grid[balls[i].y][balls[i].x] != 'G')
                    return false;
            return true;
        }
        void toggle() {
            for (auto &row : grid)
                for (char &c : row) {
                    switch (c) {
                    case '/':
                        c = '\\';
                        break;
                    case '\\':
                        c = '/';
                        break;
                    case '-':
                        c = '|';
                        break;
                    case '|':
                        c = '-';
                        break;
                    }
                }
        }
        static int reflect(char c, int dir) {
            static constexpr int corners[4][4] = {
                {2, 3, 1, 0}, {1, 3, 0, 2}, {3, 2, 0, 1}, {2, 0, 3, 1}};
            switch (c) {
            case 'Z':
                return corners[0][dir];
            case 'N':
                return corners[1][dir];
            case 'z':
                return corners[2][dir];
            case 'n':
                return corners[3][dir];
            case '/':
                return 3 - dir;
            case '\\':
                return dir ^ 1;
            case '|':
                return dir % 2 == 0 ? dir ^ 2 : dir;
            case '-':
                return dir % 2 == 1 ? dir ^ 2 : dir;
            case 'w':
            case 'b':
                return dir ^ 2;
            default:
                return dir;
            }
        }
        // Every ball inspects its destination before any ball moves. A blocked
        // exit bounces the ray back through its starting tile a second time.
        int steer() {
            int cue = -1;
            for (int i = 0; i < count; ++i) {
                auto &b = balls[i];
                char here = at(b.x, b.y, b);
                int dir = reflect(here, b.dir);
                if (dir != b.dir)
                    cue = 4;
                int x = b.x + dx[dir], y = b.y + dy[dir];
                char next = at(x, y, b);
                if (next == 'w' || next == 's' || next == 'b') {
                    if (next == 's')
                        grid[y][x] = ' ';
                    dir = reflect(here, dir ^ 2);
                    cue = next == 's' ? 2 : 4;
                }
                b.dir = dir;
            }
            return cue;
        }
        void advanceBalls() {
            for (int i = 0; i < count; i++) {
                auto &b = balls[i];
                Ball dest = b;
                dest.move();
                if (dest.x >= 0 && dest.x < side && dest.y >= 0 && dest.y < side)
                    b = dest;
            }
        }
        void step() {
            steer();
            advanceBalls();
        }
    } board;
    struct Level {
        Board start;
        int steps = 0, rating = 0;
        std::array<bool, 99> solution{};
        bool trivial(bool flipped) const {
            Board b = start;
            if (flipped)
                b.toggle();
            for (int i = 0; i < steps; i++)
                b.step();
            return b.success();
        }
    } level;
    int width = 0, height = 0, ballCount = 0, target = 0, candidates = 0;
    int time = 0, heldTicks = 0;
    bool won = false, solved = false;

    void startLevel() {
        rng = Random(score);
        width = std::min(side, 7 + rng.pick(score / 3 + 1));
        height = std::min(side, 7 + rng.pick(score / 3 + 1));
        ballCount = std::min(5, 1 + rng.pick(score / 10 + 1));
        target = std::min(20u, 5u + unsigned(rng.pick(unsigned(score) + 1u)));
        candidates = 0;
        solved = false;
    }
    void reset() override {
        score = std::max(1, record);
        startLevel();
    }
    void restart() {
        board = level.start;
        time = level.steps * stepFrames;
        heldTicks = 0;
        won = false;
    }
    void carve(Grid &grid) {
        constexpr char choices[] = "/\\/\\-|sNZnzw                    ";
        double remaining = (width - 2) * (height - 2) * (.3 + rng.unit() * (.4 - .3));
        std::vector<Ball> paths;
        for (int i = 0; i < 99 && remaining > 0; i++) {
            if (paths.empty())
                paths.push_back({1 + rng.pick(width - 3), 1 + rng.pick(height - 3), rng.pick(4)});
            Ball p = paths.back();
            paths.pop_back();
            while (true) {
                p.move();
                if (p.x < 1 || p.x >= width - 1 || p.y < 1 || p.y >= height - 1)
                    break;
                char c = choices[rng.pick(sizeof(choices) - 1)];
                bool stop = c == 'w';
                if (c == '/' || c == '\\') {
                    paths.push_back({p.x, p.y, (p.dir + 3) % 4});
                    paths.push_back({p.x, p.y, (p.dir + 1) % 4});
                } else if (c == 'N' || c == 'Z' || c == 'n' || c == 'z') {
                    int exit = Board::reflect(c, p.dir);
                    if (exit == (p.dir ^ 2))
                        break;
                    paths.push_back({p.x, p.y, exit});
                    stop = true;
                }
                char &cell = grid[p.y][p.x];
                if (cell == 'w')
                    --remaining;
                cell = c;
                if (stop)
                    break;
            }
        }
        for (auto p : paths)
            grid[p.y][p.x] = ' ';
    }
    Level generate() {
        Level l;
        auto &start = l.start;
        auto &grid = start.grid;
        for (auto &row : grid)
            row.fill('w');
        carve(grid);
        for (int i = 0; i < 99 && start.count < ballCount; i++) {
            int x = 1 + rng.pick(width - 2);
            int y = 1 + rng.pick(height - 2);
            if (grid[y][x] != ' ')
                continue;
            int d = rng.pick(4);
            for (int j = 0; j < 4; j++, d = (d + 1) % 4) {
                if (grid[y + dy[d]][x + dx[d]] != ' ')
                    continue;
                start.balls[start.count++] = {x, y, d};
                grid[y][x] = 'w';
                break;
            }
        }
        for (int i = 0; i < start.count; i++) {
            auto b = start.balls[i];
            grid[b.y][b.x] = ' ';
        }
        // Make a solvable maze by simulating a sequence of switches and placing
        // the goals where the balls stop. Count each visited tile only once.
        Board simulation = start;
        Grid visits{};
        for (int i = 0; i < 99; i++) {
            simulation.step();
            l.steps++;
            l.solution[i] = rng.unit() < .25;
            if (l.solution[i])
                simulation.toggle();
            bool goal = true;
            for (int j = 0; j < simulation.count; j++) {
                auto b = simulation.balls[j];
                bool free = grid[b.y][b.x] == ' ';
                visits[b.y][b.x] = free ? 1 : 2;
                if (!free)
                    goal = false;
            }
            if (i < target || !goal)
                continue;
            for (int j = 0; j < simulation.count; j++) {
                auto b = simulation.balls[j];
                grid[b.y][b.x] = 'G';
            }
            break;
        }
        for (auto &row : visits)
            for (char v : row)
                l.rating += v;
        l.rating -= std::max(0, l.steps - 20) * 10;
        if (!start.count)
            l.rating -= 1000;
        if (l.trivial(false) || l.trivial(true))
            l.rating -= 100;
        return l;
    }
    void nextLevel() {
        if (score < std::numeric_limits<int>::max())
            ++score;
        startLevel();
        sound(2);
    }
    void tick() override {
        if (solved) {
            if (pressed)
                nextLevel();
            return;
        }
        // One candidate per frame for 60 frames. Prefer the earliest tie.
        if (candidates < 60) {
            Level candidate = generate();
            if (!candidates || candidate.rating > level.rating)
                level = candidate;
            if (++candidates == 60) {
                restart();
                sound(2);
            }
            return;
        }
        if (pressed) {
            board.toggle();
            sound(0);
        }
        if (!held)
            heldTicks = 0;
        else if (++heldTicks == 30) {
            restart();
            sound(3);
        }
        if (time > 0) {
            // The upstream actor pool skips its first update after reset.
            int phase = (level.steps * stepFrames - time) % stepFrames;
            if (phase == 1) {
                int cue = board.steer();
                if (cue >= 0)
                    sound(cue);
            } else if (phase == moveFrames + 1)
                board.advanceBalls();
        }
        --time;
        if (time == 0) {
            won = board.success();
            sound(won ? 2 : 1);
        } else if (time == -40) {
            if (!won) {
                restart();
                sound(3);
            } else if (score == 50)
                solved = true;
            else
                nextLevel();
        }
    }
    // Six-dot terminal cells. Separate colours keep fixed corners, switches,
    // balls, breakable walls and goals legible on a scaled display.
    static void tile(int x, int y, char c) {
        constexpr int wall = 0x7890b5, mirror = 0x58ddff;
        switch (c) {
        case ' ':
            return;
        case 'G':
            glyph(x + 1, y + 1, 'G', 0x66ff91);
            return;
        case 's':
            rect(x + 1, y + 1, 4, 4, 0xff7985);
            return;
        case '|':
            rect(x + 3, y, 1, 6, mirror);
            return;
        case '-':
            rect(x, y + 3, 6, 1, mirror);
            return;
        case '/':
        case '\\':
            for (int i = 1; i <= 5; i++)
                rect(x + (c == '/' ? 6 - i : i), y + i, 1, 1, mirror);
            return;
        default:
            break;
        }
        bool flip = c == 'n' || c == 'z';
        for (int j = 0; j < 6; j++)
            for (int i = 0; i < 6; i++) {
                if ((i + j) % 2)
                    continue;
                if ((c == 'N' || c == 'n') && i < j)
                    continue;
                if ((c == 'Z' || c == 'z') && i + j > 4)
                    continue;
                rect(x + (flip ? 5 - i : i), y + (flip ? 5 - j : j), 1, 1, wall);
            }
    }
    void draw() override {
        text(63, 121, "LEVEL " + std::to_string(score));
        if (candidates < 60) {
            text(63, 56, "GENERATING");
            rect(33, 65, 60, 2, 0x263855);
            rect(33, 65, candidates, 2, 0x58ddff);
            return;
        }
        int ox = (21 - width) / 2 * 6, oy = (21 - height) / 2 * 6;
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++)
                tile(ox + x * 6, oy + y * 6, board.grid[y][x]);
        int phase = (level.steps * stepFrames - time - 2) % stepFrames;
        int offset = (time > 0 && phase > 0 && phase < moveFrames) ? phase * 6 / moveFrames : 0;
        for (int i = 0; i < board.count; i++) {
            const auto &p = board.balls[i];
            int x = ox + p.x * 6 + dx[p.dir] * offset + 3;
            int y = oy + p.y * 6 + dy[p.dir] * offset + 3;
            rect(x - 2, y - 1, 4, 2, 0xffeb3b);
            rect(x - 1, y - 2, 2, 4, 0xffeb3b);
        }
        if (time > 0)
            text(63, 5, "TIME " + std::to_string(time / stepFrames));
        else
            text(63, 5, won ? "SUCCESS" : "FAIL", won ? 0x66ff91 : 0xff7985);
        if (solved) {
            rect(16, 54, 94, 19, 0x070b15);
            text(63, 59, "50 LEVELS SOLVED");
            text(63, 68, "A TO CONTINUE", 0x58ddff);
        }
    }
};
