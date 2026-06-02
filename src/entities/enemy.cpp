#include "entities/enemy.h"
#include "world/tile_map.h"

#include <cmath>

namespace {
constexpr int kFrameW = 48;
constexpr int kFrameH = 48;
constexpr float kPatrolRange = 180.0f;
} // namespace

Enemy::Enemy(SDL_Renderer* renderer, float x, float y,
             const std::string& dir, const std::string& prefix, int scale, EnemyKind kind)
    : GameObject(renderer, x, y),
      m_kind(kind), m_dir(-1.0f), m_speed(80.0f), m_contactDamage(10),
      m_senseRange(0.0f),
      m_patrolLeft(x - kPatrolRange), m_patrolRight(x + kPatrolRange),
      m_targetX(0.0f), m_hasTarget(false), m_jumpCdMs(0.0f),
      m_desiredAnim("idle"), m_hurtMs(0.0f), m_removable(false) {
    m_width = kFrameW * scale;
    m_height = kFrameH * scale;
    m_hitInsetX = 15 * scale;
    m_hitInsetTop = 9 * scale;
    m_hitInsetBottom = 3 * scale;
    m_hitInvulnMs = 300.0f;

    // Per-kind stats + a distinct colour tint so the types read apart at a
    // glance (and brutes don't look like the boss).
    switch (kind) {
        case EnemyKind::Patrol:
            m_maxHealth = 50; m_speed = 85.0f;  m_contactDamage = 10;
            m_tint = {255, 255, 255, 255}; break;            // normal
        case EnemyKind::Chaser:
            m_maxHealth = 70; m_speed = 140.0f; m_contactDamage = 14; m_senseRange = 380.0f;
            m_tint = {255, 130, 120, 255}; break;            // red brute
        case EnemyKind::Jumper:
            m_maxHealth = 45; m_speed = 100.0f; m_contactDamage = 10; m_senseRange = 320.0f;
            m_tint = {150, 255, 170, 255}; break;            // green leaper
    }
    m_health = m_maxHealth;

    const std::string base = dir + prefix + "_";
    m_animator.add("idle",   base + "idle.png",    4, kFrameW, kFrameH, 140);
    m_animator.add("run",    base + "run.png",     6, kFrameW, kFrameH, 90);
    m_animator.add("attack", base + "attack1.png", 6, kFrameW, kFrameH, 90, true);
    m_animator.add("hurt",   base + "hurt.png",    2, kFrameW, kFrameH, 120, false);
    m_animator.add("death",  base + "death.png",   6, kFrameW, kFrameH, 110, false);
    m_animator.play("idle");
}

void Enemy::setTarget(const SDL_Rect& target) {
    m_targetX = target.x + target.w * 0.5f;
    m_hasTarget = true;
}

void Enemy::takeDamage(int amount) {
    const int before = m_health;
    GameObject::takeDamage(amount);
    if (m_health < before && !m_dead) {
        m_hurtMs = 220.0f;
    }
}

bool Enemy::wallAhead() const {
    if (m_world == nullptr) return false;
    const SDL_Rect box = hitbox();
    const int tile = TileMap::kTileDraw;
    const int probeX = (m_dir > 0.0f) ? (box.x + box.w + 1) : (box.x - 1);
    const int midY = box.y + box.h / 2;
    return m_world->isSolid(probeX / tile, midY / tile);
}

bool Enemy::ledgeAhead() const {
    if (m_world == nullptr || !m_grounded) return false;
    const SDL_Rect box = hitbox();
    const int tile = TileMap::kTileDraw;
    const int probeX = (m_dir > 0.0f) ? (box.x + box.w + 1) : (box.x - 1);
    const int belowY = box.y + box.h + 2;
    return !m_world->isSolid(probeX / tile, belowY / tile);
}

void Enemy::patrolStep() {
    if (wallAhead() || ledgeAhead()) m_dir = -m_dir;
    if (m_xpos <= m_patrolLeft) m_dir = 1.0f;
    else if (m_xpos >= m_patrolRight) m_dir = -1.0f;
    m_velocity.x = m_dir * m_speed;
    m_flip = (m_dir < 0.0f) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    m_desiredAnim = "run";
}

void Enemy::think(float dt) {
    const float dx = m_hasTarget ? (m_targetX - centerX()) : 0.0f;
    const float dist = std::fabs(dx);

    switch (m_kind) {
        case EnemyKind::Patrol:
            patrolStep();
            break;

        case EnemyKind::Chaser:
            if (m_hasTarget && dist < m_senseRange) {
                m_dir = (dx < 0.0f) ? -1.0f : 1.0f;
                m_flip = (dx < 0.0f) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
                if (dist > 56.0f && !ledgeAhead()) {
                    m_velocity.x = m_dir * m_speed; // run the player down
                    m_desiredAnim = "run";
                } else {
                    m_velocity.x = 0.0f;            // adjacent: swing
                    m_desiredAnim = "attack";
                }
            } else {
                patrolStep();
            }
            break;

        case EnemyKind::Jumper:
            patrolStep();
            // Aim toward the player when sensed.
            if (m_hasTarget && dist < m_senseRange) {
                m_dir = (dx < 0.0f) ? -1.0f : 1.0f;
                m_flip = (dx < 0.0f) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
                m_velocity.x = m_dir * m_speed;
            }
            m_jumpCdMs -= dt * 1000.0f;
            if (m_grounded && m_jumpCdMs <= 0.0f) {
                m_velocity.y = -640.0f; // hop
                m_jumpCdMs = 1300.0f;
            }
            break;
    }
}

void Enemy::update(float deltaMs) {
    const float dt = deltaMs / 1000.0f;

    if (m_dead) {
        m_velocity.x = 0.0f;
        if (m_animator.current() != "death") m_animator.play("death", true);
        moveAndCollide(dt);
        if (m_animator.current() == "death" && m_animator.finished()) m_removable = true;
        GameObject::update(deltaMs);
        return;
    }

    if (m_hurtMs > 0.0f) m_hurtMs -= deltaMs;

    think(dt);
    moveAndCollide(dt);

    if (m_hurtMs > 0.0f) {
        m_animator.play("hurt");
    } else {
        m_animator.play(m_desiredAnim);
    }
    GameObject::update(deltaMs);
}
