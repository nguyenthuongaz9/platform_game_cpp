#ifndef PLAYER_H
#define PLAYER_H

#include "entities/game_object.h"

/**
 * @brief The player-controlled Biker character (melee).
 *
 * Movement runs through GameObject physics (accel + friction, gravity, double
 * jump, tile collision). Combat is a melee swing with a hitbox in front of the
 * body and a short active window so one swing lands one hit per enemy.
 */
class Player : public GameObject {
public:
    Player(SDL_Renderer* renderer, float x, float y);

    void update(float deltaMs) override;
    void handleInput();
    void reset(float x, float y);

    bool attackActive() const { return m_attackActiveMs > 0.0f; }
    int attackDamage() const { return 25; }
    SDL_Rect attackBox() const;

    /// Restore health up to the maximum (from a health-orb pickup).
    void heal(int amount) { m_health = (m_health + amount > m_maxHealth) ? m_maxHealth : m_health + amount; }

    bool grounded() const { return m_grounded; }
    float x() const { return m_xpos; }
    float y() const { return m_ypos; }
    void requestJump() { m_wantJump = true; }     ///< Test/AI hook.
    void requestAttack() { m_wantAttack = true; }  ///< Test/AI hook.

private:
    void startAttack();
    void updateAnimation();

    int m_moveDir;
    bool m_wantJump;
    bool m_jumpHeldPrev;
    bool m_wantAttack;
    int m_jumpsLeft;
    bool m_doubleJumping;

    float m_attackActiveMs;
    float m_attackCooldownMs;
};

#endif
