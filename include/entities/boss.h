#ifndef BOSS_H
#define BOSS_H

#include "entities/enemy.h"

/**
 * @brief The Cyborg boss — a skill-based, armoured fight.
 *
 * The boss is shielded (immune) at all times EXCEPT during its Recover window,
 * which follows every special move. The fight loop is:
 *
 *   Idle -> Chase -> Windup(telegraph) -> [Charge | Slam] -> Recover(vulnerable) -> Chase
 *
 *  - Charge: after a telegraph, it dashes horizontally. Dodge by jumping over
 *    it or standing on a raised platform so it passes beneath.
 *  - Slam:   it leaps and crashes down, shocking the ground around it. Dodge by
 *    moving out of the landing zone (or being airborne).
 *  - Recover: dazed and unshielded — the only window to land hits.
 *
 * It does NOT interact with the arena traps (those are player hazards), so it
 * can never get stuck on one.
 */
class Boss : public Enemy {
public:
    Boss(SDL_Renderer* renderer, float x, float y);

    void update(float deltaMs) override;
    void takeDamage(int amount) override; ///< Only lands while vulnerable.
    void render() override;

    // Damages the player ONLY via telegraphed skills — touching the boss while
    // it is idle/chasing/recovering is safe (so the player can punish it).
    int contactDamage() const override { return charging() ? 24 : 0; }

    bool vulnerable() const { return m_state == State::Recover; }
    bool shielded() const { return !vulnerable() && !m_dead; }
    bool charging() const { return m_state == State::Charge; }

    /// True while the Slam ground shock is live (Game applies the AoE).
    bool slamShockActive() const { return m_shockMs > 0.0f; }
    /// Current shock radius in px (grows over the shock window).
    float shockRadius() const;

protected:
    void think(float) override {} // unused: update() drives the state machine

private:
    enum class State { Idle, Chase, Windup, Charge, Slam, Recover };
    void setState(State s);

    State m_state = State::Idle;
    float m_stateMs = 0.0f;
    float m_skillCdMs = 0.0f; ///< Delay before the next skill (while chasing).
    int m_skillToggle = 0;    ///< Alternates Charge / Slam.
    float m_chargeDir = 1.0f;
    bool m_leftGround = false; ///< Slam: has actually left the floor.
    float m_shockMs = 0.0f;    ///< Visible/active slam shock window.
};

#endif
