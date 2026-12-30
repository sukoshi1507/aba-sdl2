#define PETIT_TEST
#include "main.cpp"
#include <cassert>
#include <sys/stat.h>
#include <unistd.h>

static void sessions(const TitleInfo &info, int value) {
    Input a{true}, pause{false, true}, back{false, false, true};
    Session s(info, 17);
    assert(s.record == 0);
    s.tick(a);
    s.tick(a);
    assert(!s.game->held && !s.game->pressed);
    s.tick({});
    s.tick(a);
    assert(s.game->pressed);
    s.tick(back);
    s.tick(a);
    for (int i = 0; i < 18; i++)
        s.tick({i % 5 == 1});
    s.tick(pause);
    for (int i = 0; i < 50; i++)
        s.tick(a);
    assert(s.state == Session::Pause && s.game->ticks == 18);
    s.tick(pause);
    for (int i = 0; i < 5000 && s.state == Session::Playing; i++) {
        Input move;
        move.left = i % 70 < 12;
        move.right = i % 70 > 57;
        move.a = i % 3 == 0;
        s.tick(move);
    }
    int score = s.game->score, frames = s.game->ticks;
    assert(s.state == Session::Over);
    assert(Session(info, 1).record == score);
    for (int i = 0; i < 60; i++)
        s.tick({});
    assert(s.state == Session::Title && s.displayedScore() == score);
    for (int i = 0; i < 120; i++)
        s.tick({});
    assert(s.state == Session::Replay);
    draw(s);
    for (int i = 0; i < frames; i++)
        s.tick({});
    assert(s.game->over && s.game->score == score && s.game->ticks == frames);
    s.game->score = 999999;
    s.tick(back);
    assert(s.record == score && s.state == Session::Title);
    assert(s.displayedScore() == score);
    for (int i = 0; i < 120; i++)
        s.tick({});
    assert(s.state == Session::Replay);
    s.tick(pause);
    assert(s.state == Session::Playing && s.tape.empty());
    s.game->score = value;
    assert(mkdir(s.temp.c_str(), 0700) == 0);
    s.tick(back);
    assert(s.dirty && s.record == value && s.state == Session::Title);
    assert(rmdir(s.temp.c_str()) == 0);
    s.tick({});
    s.tick(back);
    assert(s.quit && !s.dirty && Session(info, 1).record == value);
    printf("%s replay %d frames, %d points, save retry OK\n", info.id, frames, score);
}
int main() {
    for (unsigned fps : {24, 30, 50, 60, 75, 120}) {
        Clock60 clock(1000000, 0);
        assert(clock.due(0) == 1);
        unsigned ticks = 0;
        for (unsigned i = 1; i <= 10 * fps; ++i)
            ticks += clock.due(i * 1000000ULL / fps);
        assert(ticks == 600 && clock.due(20000000) == 12);
    }
    screen = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGB888);
    assert(screen);
    int value = 100000;
    for (auto &t : titles)
        if (t.create != makeGame<Maztic>)
            sessions(t, ++value);
    value = 100000;
    for (auto &t : titles)
        if (t.create != makeGame<Maztic>)
            assert(Session(t, 9).record == ++value);
    Session puzzle(titles[1], 1);
    puzzle.tick({true});
    for (int i = 0; i < 60; i++)
        puzzle.tick({});
    auto &m = static_cast<Maztic &>(*puzzle.game);
    int duration = m.time;
    for (int i = 0; i < duration; i++)
        puzzle.tick({i % 20 == 10 && m.level.solution[i / 20]});
    for (int i = 0; i < 40; i++)
        puzzle.tick({});
    assert(m.score == 2 && Session(titles[1], 2).game->score == 2);
    Skizone ski;
    ski.reset();
    ski.gates.push_back({9, 2.9});
    ski.advance(false);
    ski.advance(false);
    assert(ski.score == 3);
    ski.gates.push_back({11, 2.9});
    ski.advance(false);
    assert(ski.over);
    assert(!SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_AUDIO));
    SDL_AudioSpec want{};
    want.freq = 44100;
    want.channels = 1;
    want.format = AUDIO_S16SYS;
    want.samples = 512;
    auto dev = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    assert(dev);
    play(dev, 1);
    assert(SDL_GetQueuedAudioSize(dev) > 0);
    SDL_CloseAudioDevice(dev);
#if SDL_VERSION_ATLEAST(2, 0, 14)
    int id = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 2, 8, 1);
    Controller pad;
    pad.js = SDL_JoystickOpen(id);
    assert(pad.js);
    SDL_JoystickSetVirtualAxis(pad.js, 0, 22000);
    SDL_JoystickSetVirtualButton(pad.js, 0, 1);
    SDL_JoystickUpdate();
    auto in = pad.poll();
    assert(in.a && in.right);
    SDL_JoystickSetVirtualButton(pad.js, 6, 1);
    SDL_JoystickSetVirtualButton(pad.js, 7, 1);
    SDL_JoystickUpdate();
    in = pad.poll();
    assert(in.start && in.back);
    SDL_JoystickClose(pad.js);
    SDL_JoystickDetachVirtual(id);
#endif
    SDL_FreeSurface(screen);
    SDL_Quit();
}
