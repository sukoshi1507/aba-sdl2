#pragma once
#include "darumatron.hpp"
#include "maztic.hpp"
#include "sinecircus.hpp"
#include "skizone.hpp"
#include <cstdio>
#include <fstream>
#include <memory>

struct Input {
    bool a = false, start = false, back = false, b = false, left = false, right = false, up = false,
         down = false;
};
struct TitleInfo {
    const char *id, *name, *hint;
    int accent, w, h;
    std::unique_ptr<Game> (*create)();
};
template <class T> std::unique_ptr<Game> makeGame() { return std::make_unique<T>(); }
inline constexpr TitleInfo titles[] = {
    {"sinecircus", "SINE CIRCUS", "LEFT TO NARROW    RIGHT TO WIDEN", 0xff847e, 174, 90,
     makeGame<Sinecircus>},
    {"maztic", "MAZTIC", "TAP A TO SWITCH    HOLD TO RETRY", 0x78edc4, 126, 126, makeGame<Maztic>},
    {"skizone", "SKI ZONE", "MOVE UP THROUGH THE GATES", 0x6acaff, 126, 126, makeGame<Skizone>},
    {"darumatron", "DARUMATRON", "B LEFT    A RIGHT    TAP TO FIRE", 0xffcb65, 160, 160,
     makeGame<Darumatron>}};
struct Session {
    enum State { Title, Playing, Pause, Over, Replay } state = Title;
    const TitleInfo &info;
    std::unique_ptr<Game> game;
    std::string file, temp;
    uint32_t seed;
    Input prev;
    // Replay the last run from its initial seed and the inputs per tick.
    std::vector<Input> tape;
    uint32_t replaySeed = 1;
    bool quit = false, dirty = false;
    int record = 0, age = 0, cue = -1;
    Session(const TitleInfo &t, uint32_t s)
        : info(t), file(std::string(t.id) + ".txt"), temp(file + ".tmp"), seed(s) {
        std::ifstream in(file);
        int n;
        if ((in >> n) && n >= 0 && (in >> std::ws).eof())
            record = n;
        reset();
    }
    void reset(bool replay = false) {
        game = info.create();
        game->random.seed(replay ? replaySeed : ++seed);
        game->record = record;
        game->reset();
        age = 0;
    }
    void save() {
        if (state != Replay && state != Title && game->score > record) {
            record = game->score;
            dirty = true;
        }
        if (!dirty)
            return;
        std::ofstream out(temp);
        out << record << '\n';
        out.close();
        if (out && std::rename(temp.c_str(), file.c_str()) == 0)
            dirty = false;
        else
            std::fprintf(stderr, "Cannot save %s, will retry\n", file.c_str());
    }
    bool puzzle() const { return info.create == makeGame<Maztic>; }
    void advance(Input in) {
        game->left = in.left;
        game->right = in.right;
        game->up = in.up;
        game->down = in.down;
        game->b = in.b;
        game->advance(in.a);
    }
    void tick(Input in) {
        Input old = prev;
        prev = in;
        cue = -1;
        bool start = in.start && !old.start;
        if (in.back && !old.back) {
            save();
            if (state == Title)
                quit = true;
            else {
                state = Title;
                reset();
            }
            return;
        }
        if (state == Title || state == Over) {
            if ((start || (in.a && !old.a)) && (state == Title || age > 20)) {
                reset();
                state = Playing;
                cue = 2;
                replaySeed = seed;
                tape.clear();
            } else if (state == Over && ++age >= 60) {
                state = Title;
                reset();
            } else if (state == Title && ++age >= 120 && !tape.empty()) {
                state = Replay;
                reset(true);
            }
            return;
        }
        if (state == Replay) {
            if (in.a && !old.a) {
                reset();
                state = Playing;
                cue = 2;
                replaySeed = seed;
                tape.clear();
            } else if (game->over || size_t(game->ticks) >= tape.size()) {
                reset();
                state = Title;
            } else
                advance(tape[game->ticks]);
            return;
        }
        if (start) {
            state = state == Pause ? Playing : Pause;

            return;
        }
        if (state == Pause)
            return;
        if (!puzzle())
            tape.push_back(in);
        advance(in);
        if (puzzle() && game->score > record)
            save();
        cue = game->cue;
        if (game->over) {
            state = Over;
            age = 0;
            save();
            cue = 5;
        }
    }
};
