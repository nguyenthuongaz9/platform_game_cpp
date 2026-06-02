#ifndef ENEMY_H
#define ENEMY_H

#include "entities/game_object.h"
#include <string>

/// Behaviour profiles that give the roster variety.
enum class EnemyKind {
    Patrol, ///< Walks back and forth, turning at walls/ledges/bounds.
    Chaser, ///< Senses the player and pursues; attacks when adjacent.
    Jumper  ///< Patrols but hops periodically (and toward the player).
};

/**
 * @brief A melee enemy with a selectable AI profile.
 *
 * Patrol is the basic punk. Chaser senses the player within a range and runs
 * them down (used for the tougher Cyborg "brute"). Jumper bounces around to be
 * harder to corner. The Boss subclass reuses the physics/combat and overrides
 * its own behaviour. Damages the player on contact (resolved by the Game).
 */
class Enemy : public GameObject {
public:
    Enemy(SDL_Renderer* renderer, float x, float y,
          const std::string& dir, const std::string& prefix,
          int scale = 2, EnemyKind kind = EnemyKind::Patrol);

    void update(float deltaMs) override;
    void takeDamage(int amount) override;
    void setTarget(const SDL_Rect& target);

    virtual int contactDamage() const { return m_contactDamage; }
    bool removable() const { return m_removable; }
    EnemyKind kind() const { return m_kind; }
    const std::string& animName() const { return m_animator.current(); }

protected:
    virtual void think(float dt);

    bool wallAhead() const;
    bool ledgeAhead() const;
    void patrolStep();   ///< Shared left/right patrol with turning.

    EnemyKind m_kind;
    float m_dir;
    float m_speed;
    int m_contactDamage;
    float m_senseRange;  ///< Chaser/Jumper aggro distance (px).

    float m_patrolLeft;
    float m_patrolRight;
    float m_targetX;
    bool m_hasTarget;

    float m_jumpCdMs;    ///< Jumper hop timer.

    std::string m_desiredAnim;
    float m_hurtMs;
    bool m_removable;
};

#endif
