#include "core/game.h"
#include "core/camera.h"
#include "core/input_handler.h"
#include "graphics/texture_manager.h"
#include "physics/collision.h"

#include <SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace {
const SDL_Color kWhite{235, 235, 245, 255};
const SDL_Color kGreen{70, 200, 90, 255};
const SDL_Color kRed{210, 60, 60, 255};
const SDL_Color kYellow{240, 210, 80, 255};
const SDL_Color kCyan{0, 220, 255, 255};

constexpr int kDoorMargin = 90; ///< How close to the right edge triggers level 2.
} // namespace

Game::Game()
    : is_running(false), window(nullptr), renderer(nullptr),
      m_width(0), m_height(0), m_lastTick(0),
      m_state(GameState::Menu), m_score(0), m_level(1), m_winDelayMs(0.0f),
      m_player(nullptr), m_boss(nullptr) {}

Game::~Game() {}

bool Game::init(const char* title, int xpos, int ypos, int width, int height, bool fullscreen) {
    int flags = fullscreen ? SDL_WINDOW_FULLSCREEN : 0;

    if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
        is_running = false;
        return false;
    }
    std::cout << "Subsystems Initialized!..." << std::endl;
    if (TTF_Init() != 0) {
        std::cerr << "TTF_Init failed: " << TTF_GetError() << std::endl;
    }

    window = SDL_CreateWindow(title, xpos, ypos, width, height, flags);
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
    }
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (renderer) {
        SDL_SetRenderDrawColor(renderer, 40, 40, 60, 255);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    } else {
        std::cerr << "Renderer creation failed: " << SDL_GetError() << std::endl;
    }

    m_width = width;
    m_height = height;
    std::srand(SDL_GetTicks()); // seed health-orb drop chance

    // Shared assets (parallax backdrops + fonts).
    m_parallaxDay.load("assets/maps/backgrounds/Day", renderer, 5);
    m_parallaxNight.load("assets/maps/backgrounds/Night", renderer, 5);
    m_font.load("assets/fonts/game.ttf", 24);
    m_fontBig.load("assets/fonts/game.ttf", 64);

    Camera::instance().setViewport(width, height);

    // Player exists for the whole session; each level repositions it.
    m_player = std::make_unique<Player>(renderer, 0.0f, 0.0f);

    m_state = GameState::Menu;
    is_running = true;
    return is_running;
}

void Game::startGame() {
    m_score = 0;
    loadLevel(1);
    m_state = GameState::Play;
}

void Game::loadLevel(int n) {
    m_level = n;
    m_enemies.clear();
    m_traps.clear();
    m_orbs.clear();
    m_boss = nullptr;

    const std::string path = "assets/maps/levels/level" + std::to_string(n) + ".csv";
    if (!m_map.load(path)) {
        std::cerr << "Failed to load " << path << std::endl;
    }
    Camera::instance().setMapSize(m_map.pixelWidth(), m_map.pixelHeight());

    const std::string punkDir = "assets/characters/enemies/punk/";
    const std::string cyDir = "assets/characters/bosses/cyborg/"; // reused for brutes
    auto spawn = [&](float x, float y, const std::string& dir, const std::string& prefix,
                     int scale, EnemyKind kind) {
        auto e = std::make_unique<Enemy>(renderer, x, y, dir, prefix, scale, kind);
        e->setWorld(&m_map);
        m_enemies.push_back(std::move(e));
    };
    const int groundTop = (m_map.rows() - 2) * TileMap::kTileDraw;

    if (n == 1) {
        m_player->reset(160.0f, 500.0f);
        m_player->setWorld(&m_map);
        // A varied gauntlet: patrolling punks, leaping punks, and Cyborg brutes
        // that chase. Spawned high so they drop cleanly onto a surface.
        spawn(640.0f,  300.0f, punkDir, "Punk",   2, EnemyKind::Patrol);
        spawn(1100.0f, 300.0f, cyDir,   "Cyborg", 2, EnemyKind::Chaser);
        spawn(1500.0f, 300.0f, punkDir, "Punk",   2, EnemyKind::Jumper);
        spawn(2050.0f, 300.0f, punkDir, "Punk",   2, EnemyKind::Patrol);
        spawn(2500.0f, 300.0f, cyDir,   "Cyborg", 2, EnemyKind::Chaser);
        spawn(3000.0f, 300.0f, punkDir, "Punk",   2, EnemyKind::Jumper);
        spawn(3450.0f, 300.0f, punkDir, "Punk",   2, EnemyKind::Patrol);
        spawn(3700.0f, 300.0f, cyDir,   "Cyborg", 2, EnemyKind::Chaser);

        // A few electric pillars on the open stretches (jump over them).
        const int ph = 96; // 1.5 tiles -> clearable in one jump
        for (int c : {14, 24, 32, 42}) {
            m_traps.emplace_back(c * TileMap::kTileDraw + 20, groundTop - ph, 24, ph);
        }
    } else { // boss arena
        m_player->reset(150.0f, 300.0f);
        m_player->setWorld(&m_map);
        spawn(620.0f,  250.0f, punkDir, "Punk",   2, EnemyKind::Jumper); // two adds
        spawn(1220.0f, 250.0f, cyDir,   "Cyborg", 2, EnemyKind::Chaser);
        auto boss = std::make_unique<Boss>(renderer, m_map.pixelWidth() * 0.5f, 280.0f);
        boss->setWorld(&m_map);
        m_boss = boss.get();
        m_enemies.push_back(std::move(boss));
        m_winDelayMs = 1400.0f;

        // Five electric-pillar hazards the PLAYER weaves around (boss is immune).
        // Clear of the dodge plateaus (cols 4-6, 23-25).
        const int ph = 128;
        for (int c : {8, 11, 14, 18, 21}) {
            m_traps.emplace_back(c * TileMap::kTileDraw + 20, groundTop - ph, 24, ph);
        }
    }
}

void Game::handleEvents() {
    InputHandler::instance().update();
    if (InputHandler::instance().isQuit()) {
        is_running = false;
    }
}

void Game::update() {
    const Uint32 now = SDL_GetTicks();
    float deltaMs = (m_lastTick == 0) ? 16.0f : static_cast<float>(now - m_lastTick);
    m_lastTick = now;
    // Clamp so a stall (unfocus, debugger pause) can't make entities tunnel
    // through tiles by integrating one huge step.
    if (deltaMs > 50.0f) deltaMs = 50.0f;

    const InputHandler& in = InputHandler::instance();
    const bool enter = in.isKeyPressed(SDL_SCANCODE_RETURN) ||
                       in.isKeyPressed(SDL_SCANCODE_KP_ENTER);
    const bool restart = in.isKeyPressed(SDL_SCANCODE_R);

    switch (m_state) {
        case GameState::Menu:
            if (enter) startGame();
            break;
        case GameState::Play:
            updatePlay(deltaMs);
            break;
        case GameState::GameOver:
            if (restart) startGame();
            else if (enter) m_state = GameState::Menu;
            break;
        case GameState::Win:
            if (enter || restart) m_state = GameState::Menu;
            break;
    }
}

void Game::updatePlay(float deltaMs) {
    const float dt = deltaMs / 1000.0f;

    m_player->handleInput();
    m_player->update(deltaMs);

    for (auto& e : m_enemies) {
        e->setTarget(m_player->hitbox());
        e->update(deltaMs);
    }
    for (auto& t : m_traps) t.update(deltaMs);
    for (auto& o : m_orbs) o.update(deltaMs);

    resolveCombat();

    // Reap finished corpses (but keep the boss so we can show its death + win).
    m_enemies.erase(
        std::remove_if(m_enemies.begin(), m_enemies.end(),
                       [&](const std::unique_ptr<Enemy>& e) {
                           return e->removable() && e.get() != m_boss;
                       }),
        m_enemies.end());
    m_orbs.erase(
        std::remove_if(m_orbs.begin(), m_orbs.end(),
                       [](const HealthOrb& o) { return !o.alive(); }),
        m_orbs.end());

    // Door: walking off the right edge of level 1 enters the boss arena.
    if (m_level == 1 && m_player->centerX() > m_map.pixelWidth() - kDoorMargin) {
        loadLevel(2);
        return;
    }

    // Win: boss defeated (after its death animation has played out).
    if (m_level == 2 && m_boss && m_boss->isDead()) {
        m_winDelayMs -= deltaMs;
        if (m_winDelayMs <= 0.0f) {
            m_state = GameState::Win;
            return;
        }
    }

    // Lose: player out of health.
    if (m_player->isDead()) {
        m_state = GameState::GameOver;
        return;
    }

    Camera::instance().follow(m_player->hitbox());
    (void)dt;
}

void Game::resolveCombat() {
    // Apply melee damage to an enemy; on a kill, award score.
    auto hitEnemy = [&](std::unique_ptr<Enemy>& e, int dmg) {
        const bool wasAlive = !e->isDead();
        e->takeDamage(dmg); // Boss ignores this unless it is in its Recover window
        if (wasAlive && e->isDead()) {
            if (e.get() == m_boss) {
                m_score += 1000;
            } else {
                m_score += 100;
                // ~40% chance to drop a health orb at the kill site.
                if (std::rand() % 100 < 40) {
                    const SDL_Rect h = e->hitbox();
                    m_orbs.emplace_back(h.x + h.w / 2.0f - 13.0f, static_cast<float>(h.y));
                }
            }
        }
    };

    // Melee swing damages overlapping enemies (i-frames cap it to one hit).
    if (m_player->attackActive()) {
        const SDL_Rect atk = m_player->attackBox();
        for (auto& e : m_enemies) {
            if (e->isDead() || e->invulnerable()) continue;
            if (Collision::aabb(atk, e->hitbox())) hitEnemy(e, m_player->attackDamage());
        }
    }

    // Boss Slam shockwave: shock the grounded player within the expanding ring.
    if (m_boss && m_boss->slamShockActive() &&
        !m_player->invulnerable() && !m_player->isDead() && m_player->grounded() &&
        std::fabs(m_player->centerX() - m_boss->centerX()) < m_boss->shockRadius()) {
        m_player->takeDamage(20);
    }

    // Collect health orbs on contact.
    for (auto& o : m_orbs) {
        if (o.alive() && Collision::aabb(o.box(), m_player->hitbox())) {
            m_player->heal(o.heal());
            o.collect();
        }
    }

    // Electric pillars shock the player on contact (boss is immune -> never stuck).
    for (auto& t : m_traps) {
        if (!m_player->invulnerable() && !m_player->isDead() &&
            Collision::aabb(m_player->hitbox(), t.rect())) {
            m_player->takeDamage(12);
        }
    }

    // Enemy contact damages the player. Enemies that deal no damage right now
    // (e.g. the boss when not charging) are skipped, so brushing the boss
    // between skills is safe — only telegraphed hits hurt.
    if (!m_player->invulnerable() && !m_player->isDead()) {
        for (auto& e : m_enemies) {
            if (e->isDead() || e->contactDamage() <= 0) continue;
            if (Collision::aabb(e->hitbox(), m_player->hitbox())) {
                m_player->takeDamage(e->contactDamage());
                break;
            }
        }
    }
}

void Game::drawBar(int x, int y, int w, int h, int cur, int max, SDL_Color fill) {
    if (max <= 0) max = 1;
    const float pct = std::clamp(static_cast<float>(cur) / max, 0.0f, 1.0f);

    SDL_Rect bg{x, y, w, h};
    SDL_SetRenderDrawColor(renderer, 20, 20, 28, 220);
    SDL_RenderFillRect(renderer, &bg);

    SDL_Rect fg{x + 2, y + 2, static_cast<int>((w - 4) * pct), h - 4};
    SDL_SetRenderDrawColor(renderer, fill.r, fill.g, fill.b, fill.a);
    SDL_RenderFillRect(renderer, &fg);

    SDL_SetRenderDrawColor(renderer, 235, 235, 245, 255);
    SDL_RenderDrawRect(renderer, &bg);

    SDL_SetRenderDrawColor(renderer, 40, 40, 60, 255); // restore clear colour
}

void Game::renderPlay() {
    Parallax& sky = (m_level == 2) ? m_parallaxNight : m_parallaxDay;
    sky.render(renderer, Camera::instance().x(), m_width, m_height);
    m_map.render(renderer);
    for (const auto& t : m_traps) t.render(renderer);
    for (const auto& o : m_orbs) o.render(renderer);
    for (auto& e : m_enemies) {
        e->render();
    }
    if (m_player) {
        m_player->render();
    }
}

void Game::renderHUD() {
    m_font.draw(renderer, "HP", 18, 12, kWhite);
    drawBar(60, 16, 220, 22, m_player->health(), m_player->maxHealth(), kGreen);

    m_font.draw(renderer, "SCORE " + std::to_string(m_score), m_width - 210, 12, kYellow);

    if (m_level == 2 && m_boss && !m_boss->isDead()) {
        const bool vuln = m_boss->vulnerable();
        const std::string label = vuln ? "CYBORG  [VULNERABLE - HIT NOW!]" : "CYBORG  [SHIELDED]";
        m_font.draw(renderer, label, m_width / 2, 8, vuln ? kYellow : kCyan, true);
        drawBar(m_width / 2 - 200, 40, 400, 20,
                m_boss->health(), m_boss->maxHealth(), vuln ? kRed : kCyan);
    }
}

void Game::renderOverlay(const std::string& title, const std::string& prompt,
                         SDL_Color titleColor) {
    // Dark wash so text reads over whatever was drawn behind it.
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
    SDL_Rect full{0, 0, m_width, m_height};
    SDL_RenderFillRect(renderer, &full);
    SDL_SetRenderDrawColor(renderer, 40, 40, 60, 255);

    m_fontBig.draw(renderer, title, m_width / 2, static_cast<int>(m_height * 0.30f),
                   titleColor, true);
    m_font.draw(renderer, prompt, m_width / 2, static_cast<int>(m_height * 0.55f),
                kWhite, true);
}

void Game::render() {
    SDL_SetRenderDrawColor(renderer, 15, 15, 25, 255);
    SDL_RenderClear(renderer);

    switch (m_state) {
        case GameState::Menu:
            m_parallaxDay.render(renderer, 0, m_width, m_height);
            renderOverlay("CYBER BRAWLER", "PRESS ENTER TO START", kYellow);
            m_font.draw(renderer, "MOVE A/D    JUMP SPACE (x2 = DOUBLE JUMP)    ATTACK J",
                        m_width / 2, static_cast<int>(m_height * 0.66f), kWhite, true);
            break;
        case GameState::Play:
            renderPlay();
            renderHUD();
            break;
        case GameState::GameOver:
            renderPlay();
            renderOverlay("GAME OVER", "PRESS R TO RETRY    ENTER FOR MENU", kRed);
            break;
        case GameState::Win:
            renderPlay();
            renderOverlay("YOU WIN!", "SCORE " + std::to_string(m_score) + "    ENTER FOR MENU",
                          kGreen);
            break;
    }
    SDL_RenderPresent(renderer);
}

void Game::debugStartArena() {
    m_score = 0;
    loadLevel(2);
    if (m_boss) {
        m_player->reset(m_boss->centerX() - 240.0f, 300.0f);
        m_player->setWorld(&m_map);
    }
    m_state = GameState::Play;
}

void Game::debugStartLevel1() {
    startGame();                       // loads level 1, state = Play
    m_player->reset(880.0f, 300.0f);   // partway in, near a plateau + enemies
    m_player->setWorld(&m_map);
}

bool Game::smokeTest(int frames) {
    startGame(); // -> level 1
    const int half = frames / 2;
    bool sawVulnerable = false;
    for (int i = 0; i < frames; ++i) {
        if (i == half && m_level == 1) {
            loadLevel(2); // exercise the boss arena, AI, traps, HUD boss bar
            // Stand near the boss so its skill cycle engages (no input in smoke).
            m_player->reset(m_boss->centerX() - 130.0f, 300.0f);
            m_player->setWorld(&m_map);
        }
        handleEvents();   // pump SDL (no synthetic input)

        if (m_state == GameState::Play) {
            if (i % 7 == 0) m_player->requestAttack(); // exercise melee + boss damage
            updatePlay(16.6f);
            if (m_boss && m_boss->vulnerable()) sawVulnerable = true; // skill cycle ran
        }
        render();
        if (m_state == GameState::GameOver) {
            break;
        }
    }
    std::cout << "smokeTest: level=" << m_level
              << " state=" << static_cast<int>(m_state)
              << " score=" << m_score
              << " playerHP=" << m_player->health()
              << " enemies=" << m_enemies.size()
              << " bossVulnSeen=" << (sawVulnerable ? 1 : 0)
              << " bossHP=" << (m_boss ? m_boss->health() : -1) << std::endl;
    return true;
}

void Game::clean() {
    // Free every SDL-backed resource BEFORE SDL_Quit/TTF_Quit, otherwise the
    // members' own destructors would run after SDL is gone (use-after-quit).
    m_enemies.clear();
    m_traps.clear();
    m_orbs.clear();
    m_player.reset();
    m_map.releaseTexture();
    m_parallaxDay.clear();
    m_parallaxNight.clear();
    m_font.close();
    m_fontBig.close();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    renderer = nullptr;
    window = nullptr;
    TTF_Quit();
    SDL_Quit();
    std::cout << "Game Cleaned" << std::endl;
}
