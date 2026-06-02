#include "core/game.h"
#include "core/tests.h"

#include <cstring>

Game *game = nullptr;

int main(int argc, char *argv[]) {
    // Headless self-test mode (used by QA / CI): run pure-logic checks and exit.
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--test") == 0) {
            return runSelfTests();
        }
    }

    // Headless integration driver: boot the real game and run the Play loop.
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke") == 0) {
            SDL_SetMainReady();
            Game g;
            if (!g.init("smoke", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 640, false)) {
                return 1;
            }
            const bool ok = g.smokeTest(600);
            g.clean();
            return ok ? 0 : 1;
        }
    }

    const int FPS = 60;
    const int frameDelay = 1000 / FPS;

    Uint32 frameStart;
    int frameTime;

    // We build with SDL_MAIN_HANDLED (MinGW cannot link the MSVC SDL2main lib),
    // so SDL requires an explicit readiness signal before initialization.
    SDL_SetMainReady();

    bool arena = false, level1 = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--arena") == 0) arena = true;
        if (std::strcmp(argv[i], "--level1") == 0) level1 = true;
    }

    game = new Game();
    game->init("Platformer Game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 640, false);
    if (arena) {
        game->debugStartArena();  // jump straight into the boss fight (QA)
    } else if (level1) {
        game->debugStartLevel1(); // jump into level 1 (QA/screenshots)
    }

    while (game->running()) {
        frameStart = SDL_GetTicks();

        game->handleEvents();
        game->update();
        game->render();

        frameTime = SDL_GetTicks() - frameStart;

        if (frameDelay > frameTime) {
            SDL_Delay(frameDelay - frameTime);
        }
    }

    game->clean();
    delete game;
    game = nullptr;
    return 0;
}
