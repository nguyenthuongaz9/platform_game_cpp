#include "core/tests.h"

#include "entities/boss.h"
#include "entities/enemy.h"
#include "entities/health_orb.h"
#include "entities/player.h"
#include "physics/collision.h"
#include "physics/vector2d.h"
#include "world/tile_map.h"
#include "world/trap.h"

#include <SDL.h>
#include <SDL_image.h>
#include <cmath>
#include <iostream>

namespace {
int g_failures = 0;

void check(bool cond, const std::string& name) {
    if (cond) {
        std::cout << "  [PASS] " << name << std::endl;
    } else {
        std::cout << "  [FAIL] " << name << std::endl;
        ++g_failures;
    }
}
} // namespace

int runSelfTests() {
    std::cout << "=== GamePlatformer self-tests ===" << std::endl;

    // --- Vector2D ---
    {
        Vector2D a(3.0f, 4.0f);
        Vector2D b(1.0f, 2.0f);
        a.add(b);
        check(a.x == 4.0f && a.y == 6.0f, "Vector2D::add");
        a.sub(b);
        check(a.x == 3.0f && a.y == 4.0f, "Vector2D::sub");
    }

    // --- AABB overlap ---
    {
        SDL_Rect a{0, 0, 10, 10};
        SDL_Rect overlap{5, 5, 10, 10};
        SDL_Rect apart{20, 20, 5, 5};
        SDL_Rect touching{10, 0, 10, 10}; // shares an edge only
        check(Collision::aabb(a, overlap), "AABB detects overlap");
        check(!Collision::aabb(a, apart), "AABB rejects separated boxes");
        check(!Collision::aabb(a, touching), "AABB edge-touch is not overlap");
    }

    // --- TileMap parsing + collision ---
    {
        TileMap map;
        const bool loaded = map.load("assets/maps/levels/level1.csv");
        check(loaded, "TileMap loads level1.csv");
        check(map.cols() == 60 && map.rows() == 14, "TileMap dimensions 60x14");

        // Side walls (col 0) are solid; open air just inside is not.
        check(map.isSolid(0, 0), "left wall tile is solid");
        check(!map.isSolid(1, 0), "open-air tile is not solid");
        // Ground floor (bottom rows) is solid.
        check(map.isSolid(5, 13), "ground tile is solid");
        // Out-of-bounds is treated as solid.
        check(map.isSolid(-1, 5) && map.isSolid(999, 5), "out-of-bounds is solid");

        const int tile = TileMap::kTileDraw;
        SDL_Rect inGround{5 * tile, 13 * tile + 8, 20, 20};
        SDL_Rect inAir{5 * tile, 2 * tile, 20, 20};
        check(map.rectCollides(inGround), "rectCollides hits ground");
        check(!map.rectCollides(inAir), "rectCollides clears open air");
    }

    // --- Player physics integration (gravity + tile collision settle). ---
    // Needs a renderer for the Player's animator; force SDL's dummy drivers so
    // this runs headless on CI without a display.
    {
        _putenv("SDL_VIDEODRIVER=dummy");
        _putenv("SDL_AUDIODRIVER=dummy");
        SDL_SetMainReady();
        if (SDL_Init(SDL_INIT_VIDEO) == 0) {
            IMG_Init(IMG_INIT_PNG);
            SDL_Window* win = SDL_CreateWindow("t", 0, 0, 800, 640, SDL_WINDOW_HIDDEN);
            SDL_Renderer* ren = SDL_CreateRenderer(win, -1, 0);

            // Inner scope: all texture-owning entities must be destroyed BEFORE
            // SDL_Quit below, or their destructors free textures after SDL exits.
            {
            TileMap world;
            world.load("assets/maps/levels/level1.csv");

            Player p(ren, 192.0f, 200.0f); // spawn airborne above the floor
            p.setWorld(&world);
            for (int i = 0; i < 180; ++i) {
                p.update(16.6f); // simulate ~3s at 60 FPS, no input
            }

            // Ground top is row 12 -> y = 768; the player's feet should rest
            // there. Box: height 96, top inset 18, bottom inset 6 -> rest y=678.
            check(p.grounded(), "player becomes grounded after falling");
            check(std::fabs(p.y() - 678.0f) < 2.0f, "player rests on floor (no fall-through)");

            // Player attack hitbox sits in front of the body (facing right).
            const SDL_Rect pbox = p.hitbox();
            const SDL_Rect atk = p.attackBox();
            check(atk.x >= pbox.x + pbox.w - 1, "attack box reaches in front of player");

            // Reachability: a single jump must clear a 2-tile (128px) platform.
            const float restY = p.y();
            p.requestJump();
            float peakY = restY;
            for (int i = 0; i < 28; ++i) {
                p.update(16.6f);
                if (p.y() < peakY) peakY = p.y();
            }
            check(restY - peakY >= 132.0f, "single jump clears a 2-tile platform");

            // --- Enemy damage + i-frames + death ---
            Enemy punk(ren, 500.0f, 500.0f, "assets/characters/enemies/punk/", "Punk", 2);
            punk.setWorld(&world);
            const int h0 = punk.health();
            punk.takeDamage(20);
            check(punk.health() == h0 - 20 && !punk.isDead(), "enemy takes damage");
            check(punk.invulnerable(), "enemy gains i-frames after a hit");
            punk.takeDamage(20);
            check(punk.health() == h0 - 20, "i-frames block rapid re-hits");
            for (int i = 0; i < 40; ++i) punk.update(16.6f); // ~660ms clears 300ms i-frames
            check(!punk.invulnerable(), "enemy i-frames expire over time");
            punk.takeDamage(1000);
            check(punk.isDead(), "enemy dies when health is depleted");
            for (int i = 0; i < 50; ++i) punk.update(16.6f); // play out death
            check(punk.removable(), "dead enemy becomes removable (no lingering duplicate)");

            // --- Strategic Boss: armoured except during its Recover window ---
            Boss boss(ren, 2600.0f, 300.0f);
            boss.setWorld(&world);
            check(boss.maxHealth() == 240, "boss has 240 HP");
            check(boss.shielded() && !boss.vulnerable(), "boss starts shielded");
            const int bh = boss.health();
            boss.takeDamage(50);
            check(boss.health() == bh, "shielded boss ignores damage");

            // Drive it with a nearby target until its skill cycle opens a
            // vulnerable window; damage must only land there.
            SDL_Rect near{static_cast<int>(boss.centerX()) + 50, 300, 40, 80};
            bool sawVuln = false;
            int hpInVuln = bh;
            for (int i = 0; i < 400 && !sawVuln; ++i) {
                boss.setTarget(near);
                boss.update(16.6f);
                if (boss.vulnerable()) {
                    sawVuln = true;
                    boss.takeDamage(30);
                    hpInVuln = boss.health();
                }
            }
            check(sawVuln, "boss opens a vulnerable window after a skill");
            check(hpInVuln < bh, "boss takes damage only while vulnerable");

            // --- Trap hazard rect (player-only; never touches the boss) ---
            Trap trap(640, 600, 26, 128);
            check(trap.rect().w == 26 && trap.rect().h == 128, "trap exposes a hazard rect");

            // --- Health orb drop + heal (capped at max HP) ---
            HealthOrb orb(700.0f, 400.0f, 30);
            check(orb.alive() && orb.heal() == 30, "health orb carries a heal amount");
            orb.collect();
            check(!orb.alive(), "health orb is consumed on pickup");

            Player healTest(ren, 100.0f, 100.0f);
            healTest.takeDamage(40);
            check(healTest.health() == 60, "player takes damage");
            healTest.heal(25);
            check(healTest.health() == 85, "health orb restores HP");
            healTest.heal(1000);
            check(healTest.health() == healTest.maxHealth(), "heal is capped at max HP");

            // --- Level 2 (boss arena) parses ---
            TileMap arena;
            check(arena.load("assets/maps/levels/level2.csv"), "level2.csv (boss arena) loads");
            arena.releaseTexture();
            } // entities destroyed here, while SDL is still initialised

            SDL_DestroyRenderer(ren);
            SDL_DestroyWindow(win);
            IMG_Quit();
            SDL_Quit();
        } else {
            std::cout << "  [SKIP] physics sim (SDL_Init failed: " << SDL_GetError() << ")" << std::endl;
        }
    }

    std::cout << "=== " << (g_failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED")
              << " (" << g_failures << " failures) ===" << std::endl;
    return g_failures == 0 ? 0 : 1;
}
