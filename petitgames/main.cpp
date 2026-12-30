// Petit Games, SDL2 fan port for Pinedra Collection.
#include "view.hpp"
#include <cstring>

// Keep simulation at 60 Hz independently of the presentation rate.
// Carry fractions across frames and bound catch-up after a long stall.
struct Clock60 {
    Uint64 hz, last, credit;
    Clock60(Uint64 frequency, Uint64 now) : hz(frequency), last(now), credit(hz) {}
    unsigned due(Uint64 now) {
        credit += std::min(now - last, hz / 5) * 60;
        last = now;
        unsigned steps = credit / hz;
        credit %= hz;
        return steps;
    }
    Uint32 waitMs() const { return ((hz - credit) * 1000 + 60 * hz - 1) / (60 * hz); }
};

struct Controller {
    SDL_Joystick *js = nullptr;
    Input poll() {
        if (js && !SDL_JoystickGetAttached(js)) {
            SDL_JoystickClose(js);
            js = nullptr;
        }
        if (!js && SDL_NumJoysticks() > 0)
            js = SDL_JoystickOpen(0);
        auto key = SDL_GetKeyboardState(nullptr);
        auto button = [&](int i) {
            return js && SDL_JoystickNumButtons(js) > i && SDL_JoystickGetButton(js, i);
        };
        Input in;
        in.a = button(0) || key[SDL_SCANCODE_Z] || key[SDL_SCANCODE_RETURN];
        in.a |= key[SDL_SCANCODE_SPACE];
        in.b = button(1) || key[SDL_SCANCODE_X];
        int hat = js && SDL_JoystickNumHats(js) > 0 ? SDL_JoystickGetHat(js, 0) : 0;
        int x = 0, y = 0;
        if (js && SDL_JoystickNumAxes(js) >= 2) {
            x = SDL_JoystickGetAxis(js, 0);
            y = SDL_JoystickGetAxis(js, 1);
        }
        in.left = key[SDL_SCANCODE_LEFT] || (hat & SDL_HAT_LEFT) || x < -14500;
        in.right = key[SDL_SCANCODE_RIGHT] || (hat & SDL_HAT_RIGHT) || x > 14500;
        in.up = key[SDL_SCANCODE_UP] || (hat & SDL_HAT_UP) || y < -14500;
        in.down = key[SDL_SCANCODE_DOWN] || (hat & SDL_HAT_DOWN) || y > 14500;
        in.start = button(7) || key[SDL_SCANCODE_P] || key[SDL_SCANCODE_F1];
        in.back = button(6) || key[SDL_SCANCODE_ESCAPE];
        return in;
    }
};
static void play(SDL_AudioDeviceID dev, int cue) {
    if (!dev || cue < 0 || SDL_GetQueuedAudioSize(dev) > 8820)
        return;
    int16_t samples[2800];
    double phase = 0;
    for (int i = 0; i < 2800; ++i) {
        double t = i / 2800.;
        double hz = cue == 0   ? 1100 - 950 * t
                    : cue == 1 ? 180 - 130 * t
                    : cue == 5 ? 320 - 280 * t
                    : cue == 2 ? 540 + 760 * t
                    : cue == 3 ? 220 + 400 * t
                               : 140 + 180 * t;
        phase += hz / 44100;
        samples[i] =
            int16_t(4600 * (1 - t) * (1 - t) * (4 * std::abs(phase - std::floor(phase) - .5) - 1));
    }
    SDL_QueueAudio(dev, samples, sizeof samples);
}
#ifndef PETIT_TEST
int main(int argc, char **argv) {
    const TitleInfo *title = nullptr;
    for (auto &t : titles)
        if (argc >= 2 && !strcmp(t.id, argv[1]))
            title = &t;
    if (!title)
        return 1;
    bool check = argc == 3 && !strcmp(argv[2], "--check");
    Session g(*title, check ? 111 : static_cast<uint32_t>(SDL_GetPerformanceCounter()));
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK))
        return 1;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    auto window = SDL_CreateWindow(g.info.name, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640,
                                   480, check ? SDL_WINDOW_HIDDEN : SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!window)
        return 1;
    const char *vsync = std::getenv("PND_VSYNC");
    auto r = SDL_CreateRenderer(window, -1,
                                vsync && !strcmp(vsync, "0") ? 0 : SDL_RENDERER_PRESENTVSYNC);
    if (!r)
        r = SDL_CreateRenderer(window, -1, 0);
    if (!r || SDL_RenderSetLogicalSize(r, 640, 480))
        return 1;
    auto texture =
        SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, 640, 480);
    screen = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGB888);
    if (!screen || !texture)
        return 1;
    SDL_AudioDeviceID dev = 0;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_AudioSpec want{};
        want.freq = 44100;
        want.channels = 1;
        want.format = AUDIO_S16SYS;
        want.samples = 512;
        dev = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
        if (dev)
            SDL_PauseAudioDevice(dev, 0);
    }
    Controller pad;
    Clock60 clock(SDL_GetPerformanceFrequency(), SDL_GetPerformanceCounter());
    int status = 0;
    for (unsigned i = 0; !g.quit; ++i) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev))
            if (ev.type == SDL_QUIT)
                g.quit = true;
        if (g.quit)
            break;
        unsigned steps = check ? 1 : clock.due(SDL_GetPerformanceCounter());
        if (!steps) {
            SDL_Delay(clock.waitMs());
            continue;
        }
        Input in = pad.poll();
        if (check) {
            in = {};
            in.a = i == 10 || i == 32;
            in.left = i >= 15 && i < 36;
            in.right = i >= 84;
            in.start = i == 40 || i == 70;
        }
        while (steps-- && !g.quit) {
            g.tick(in);
            if (dev && g.state == Session::Pause)
                SDL_ClearQueuedAudio(dev);
            play(dev, g.cue);
        }
        draw(g);
        if (SDL_UpdateTexture(texture, nullptr, screen->pixels, screen->pitch) ||
            SDL_RenderClear(r) || SDL_RenderCopy(r, texture, nullptr, nullptr)) {
            status = 2;
            break;
        }
        SDL_RenderPresent(r);
#ifdef ABA_FRAME
        ABA_FRAME(int(g.state), g.game->score);
#endif
        if (check) {
            if (i == 9 || i == 28 || i == 45 || i == 65 || i == 93 || i == 150)
                if (SDL_SaveBMP(screen, ("frame" + std::to_string(i) + ".bmp").c_str())) {
                    status = 3;
                    break;
                }
            if (i >= 151)
                break;
        }
    }
    if (!check)
        g.save();
    if (pad.js)
        SDL_JoystickClose(pad.js);
    if (dev)
        SDL_CloseAudioDevice(dev);
    SDL_FreeSurface(screen);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
#endif
