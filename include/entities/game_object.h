#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include "graphics/animator.h"
#include "physics/vector2d.h"
#include <SDL.h>

class TileMap; // collision world (non-owning); full def needed only in .cpp

/**
 * @brief Base class for every drawable, animated, physical entity.
 *
 * Holds position/size, a facing flip, an Animator (which owns the textures),
 * plus a shared physics body (velocity, gravity, tile collision, grounding)
 * and a combat body (health, invulnerability, damage). Player, Enemy and Boss
 * all inherit these so movement and combat behave identically across them.
 */
class GameObject {
public:
    GameObject(SDL_Renderer* renderer, float x, float y);
    virtual ~GameObject() = default;

    /// Advance state by @p deltaMs. Base steps the animation + invuln timer.
    virtual void update(float deltaMs);
    virtual void render();

    /// Provide the world used for tile collision (not owned).
    void setWorld(const TileMap* world) { m_world = world; }

    /**
     * @brief World-space collision/combat box in pixels.
     * Defaults to the full draw rect; subclasses inset it (m_hitInset*) so the
     * box hugs the character art. Shared by tile collision and combat.
     */
    SDL_Rect hitbox() const;

    // --- Combat ---
    virtual void takeDamage(int amount);
    bool isDead() const { return m_dead; }
    bool invulnerable() const { return m_invulnMs > 0.0f; }
    int health() const { return m_health; }
    int maxHealth() const { return m_maxHealth; }

    float centerX() const { return m_xpos + m_width * 0.5f; }
    float centerY() const { return m_ypos + m_height * 0.5f; }

protected:
    // --- Physics body (pixels / second) ---
    void resolveHorizontal(float dx);
    void resolveVertical(float dy);
    void updateGrounded();
    /// Integrate gravity + velocity and resolve tile collisions for this frame.
    void moveAndCollide(float dt);

    float m_xpos;
    float m_ypos;
    int m_width;   ///< On-screen draw width (frame width may be scaled up).
    int m_height;  ///< On-screen draw height.

    // Collision box inset relative to the draw rect (0 = use the full rect).
    int m_hitInsetX = 0;
    int m_hitInsetTop = 0;
    int m_hitInsetBottom = 0;

    Vector2D m_velocity;          ///< px/second.
    const TileMap* m_world = nullptr; ///< Non-owning collision world.
    bool m_grounded = false;
    float m_gravity = 1600.0f;    ///< Downward accel (px/s^2).
    float m_maxFall = 1200.0f;    ///< Terminal fall speed.

    // --- Combat body ---
    int m_maxHealth = 100;
    int m_health = 100;
    bool m_dead = false;
    float m_invulnMs = 0.0f;      ///< Damage-immunity window remaining.
    float m_hitInvulnMs = 400.0f; ///< i-frames granted after a hit lands.

    SDL_Renderer* m_renderer;
    Animator m_animator;
    SDL_RendererFlip m_flip;
    SDL_Color m_tint{255, 255, 255, 255}; ///< Per-entity colour mod (white = none).
};

#endif
