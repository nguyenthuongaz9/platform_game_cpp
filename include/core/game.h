#ifndef GAME_H
#define GAME_H

#include "entities/boss.h"
#include "entities/enemy.h"
#include "entities/health_orb.h"
#include "entities/player.h"
#include "graphics/parallax.h"
#include "graphics/text.h"
#include "world/tile_map.h"
#include "world/trap.h"

#include <SDL.h>
#include <iostream>
#include <memory>
#include <vector>

/// High-level flow states (the GameStateManager).
enum class GameState { Menu, Play, GameOver, Win };

class Game {
public:
    Game();
    ~Game();

    bool init(const char* title, int xpos, int ypos, int width, int height, bool fullscreen);

    void handleEvents();
    void update();
    void render();
    void clean();

    bool running() { return is_running; }

    /// Headless integration driver: runs the real Play pipeline (AI, combat,
    /// HUD, both levels) for @p frames with no input. Returns false on trouble.
    bool smokeTest(int frames);

    /// Debug/QA: jump straight into the boss arena with the player near the
    /// boss (so its skill cycle engages immediately). Used by `--arena`.
    void debugStartArena();

    /// Debug/QA: start Level 1 with the player partway in (for screenshots).
    void debugStartLevel1();

private:
    // Flow ------------------------------------------------------------------
    void startGame();        ///< Reset score/lives and enter level 1.
    void loadLevel(int n);   ///< Load map n, place player, spawn entities.
    void updatePlay(float deltaMs);
    void resolveCombat();    ///< Player hits enemies; enemies touch player.

    // Rendering -------------------------------------------------------------
    void renderPlay();
    void renderHUD();
    void renderOverlay(const std::string& title, const std::string& prompt,
                       SDL_Color titleColor);
    void drawBar(int x, int y, int w, int h, int cur, int max, SDL_Color fill);

    bool is_running;
    SDL_Window* window;
    SDL_Renderer* renderer;
    int m_width;
    int m_height;
    Uint32 m_lastTick;

    GameState m_state;
    int m_score;
    int m_level;
    float m_winDelayMs; ///< Short delay after boss dies before the Win screen.

    std::unique_ptr<Player> m_player;
    TileMap m_map;
    std::vector<std::unique_ptr<Enemy>> m_enemies;
    Boss* m_boss; ///< Non-owning view into m_enemies (null on non-boss levels).

    std::vector<Trap> m_traps;        ///< Electric-pillar hazards (player only).
    std::vector<HealthOrb> m_orbs;    ///< Health pickups dropped by slain enemies.

    Parallax m_parallaxDay;   ///< Level 1 backdrop.
    Parallax m_parallaxNight; ///< Boss arena backdrop.
    Text m_font;    ///< HUD / prompts.
    Text m_fontBig; ///< Big titles.
};

#endif
