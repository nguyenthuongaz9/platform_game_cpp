#include "entities/boss.h"
#include "core/camera.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kActivate    = 600.0f;
constexpr float kWindupMs    = 650.0f;
constexpr float kChargeMs    = 520.0f;
constexpr float kChargeSpeed = 460.0f;
constexpr float kSlamJump    = -820.0f;
constexpr float kRecoverMs   = 1900.0f;
constexpr float kSkillCd     = 1300.0f;
constexpr float kShockMs     = 420.0f;  ///< Slam shock visible + damage window.
constexpr float kShockMinR   = 56.0f;
constexpr float kShockMaxR   = 210.0f;
} // namespace

Boss::Boss(SDL_Renderer* renderer, float x, float y)
    : Enemy(renderer, x, y, "assets/characters/bosses/cyborg/", "Cyborg", 3) {
    m_maxHealth = 240;
    m_health = 240;
    m_contactDamage = 24;
    m_speed = 130.0f;
}

void Boss::setState(State s) {
    m_state = s;
    m_stateMs = 0.0f;
}

void Boss::takeDamage(int amount) {
    if (m_state != State::Recover) {
        return; // armoured outside the recovery window
    }
    Enemy::takeDamage(amount);
}

float Boss::shockRadius() const {
    const float progress = 1.0f - std::max(0.0f, m_shockMs) / kShockMs; // 0 -> 1
    return kShockMinR + (kShockMaxR - kShockMinR) * progress;
}

void Boss::update(float deltaMs) {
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
    if (m_shockMs > 0.0f) m_shockMs -= deltaMs;
    m_stateMs += deltaMs;

    const float dx = m_hasTarget ? (m_targetX - centerX()) : 0.0f;
    const float dist = std::fabs(dx);
    std::string anim = "idle";

    switch (m_state) {
        case State::Idle:
            m_velocity.x = 0.0f;
            if (m_hasTarget && dist < kActivate) setState(State::Chase);
            break;

        case State::Chase:
            m_skillCdMs -= deltaMs;
            if (dist > kActivate) { setState(State::Idle); break; }
            m_dir = (dx < 0.0f) ? -1.0f : 1.0f;
            m_flip = (dx < 0.0f) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            if (dist > 96.0f && !ledgeAhead()) {
                m_velocity.x = m_dir * m_speed;
                anim = "run";
            } else {
                m_velocity.x = 0.0f;
            }
            if (m_skillCdMs <= 0.0f) setState(State::Windup);
            break;

        case State::Windup:
            m_velocity.x = 0.0f;
            anim = "attack";
            m_dir = (dx < 0.0f) ? -1.0f : 1.0f;
            m_flip = (dx < 0.0f) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            m_chargeDir = m_dir;
            if (m_stateMs >= kWindupMs) {
                if (m_skillToggle == 0) {
                    setState(State::Charge);
                } else {
                    setState(State::Slam);
                    m_velocity.y = kSlamJump;
                    m_grounded = false;
                    m_leftGround = false;
                }
                m_skillToggle ^= 1;
            }
            break;

        case State::Charge:
            m_velocity.x = m_chargeDir * kChargeSpeed;
            anim = "run";
            if (m_stateMs >= kChargeMs) setState(State::Recover);
            break;

        case State::Slam:
            m_velocity.x = 0.0f;
            anim = "jump";
            if (!m_grounded) m_leftGround = true;
            if (m_leftGround && m_grounded) {
                m_shockMs = kShockMs; // visible ground shock + damage window
                setState(State::Recover);
            }
            break;

        case State::Recover:
            m_velocity.x = 0.0f;
            anim = "hurt";
            if (m_stateMs >= kRecoverMs) {
                m_skillCdMs = kSkillCd;
                setState(State::Chase);
            }
            break;
    }

    moveAndCollide(dt);

    if (m_hurtMs > 0.0f) {
        m_animator.play("hurt");
    } else {
        m_animator.play(anim);
    }
    GameObject::update(deltaMs);
}

void Boss::render() {
    Enemy::render();
    if (m_dead) {
        return;
    }
    const Camera& cam = Camera::instance();
    const SDL_Rect b = hitbox();
    const int cx = b.x + b.w / 2 - cam.x();

    // Ground slam shockwave — a bright expanding arc on the floor.
    if (m_shockMs > 0.0f) {
        const int r = static_cast<int>(shockRadius());
        const int gy = b.y + b.h - cam.y();
        for (int o = 0; o < 3; ++o) {
            const int rr = r - o * 8;
            if (rr <= 0) continue;
            SDL_SetRenderDrawColor(m_renderer, 255, 220, 80, o == 0 ? 240 : 120);
            SDL_Rect z{cx - rr, gy - 10 - o * 4, rr * 2, 8};
            SDL_RenderDrawRect(m_renderer, &z);
        }
    }

    SDL_Rect ring{b.x - cam.x() - 6, b.y - cam.y() - 6, b.w + 12, b.h + 12};
    if (m_state == State::Recover) {
        const bool on = static_cast<int>(m_stateMs / 110.0f) % 2 == 0;
        SDL_SetRenderDrawColor(m_renderer, 255, 220, 60, on ? 230 : 90);
        SDL_RenderDrawRect(m_renderer, &ring);
    } else if (m_state == State::Windup) {
        const bool on = static_cast<int>(m_stateMs / 80.0f) % 2 == 0;
        SDL_SetRenderDrawColor(m_renderer, 255, 70, 70, on ? 250 : 90);
        SDL_RenderDrawRect(m_renderer, &ring);
        SDL_Rect r2{ring.x - 3, ring.y - 3, ring.w + 6, ring.h + 6};
        SDL_RenderDrawRect(m_renderer, &r2);
    } else if (m_state == State::Charge) {
        // Orange motion aura + trailing streaks opposite the dash direction.
        SDL_SetRenderDrawColor(m_renderer, 255, 150, 40, 230);
        SDL_RenderDrawRect(m_renderer, &ring);
        for (int t = 1; t <= 3; ++t) {
            SDL_Rect tr{ring.x - static_cast<int>(m_chargeDir) * t * 14, ring.y,
                        ring.w, ring.h};
            SDL_SetRenderDrawColor(m_renderer, 255, 150, 40, 120 - t * 30);
            SDL_RenderDrawRect(m_renderer, &tr);
        }
    } else {
        SDL_SetRenderDrawColor(m_renderer, 0, 220, 255, 170);
        SDL_RenderDrawRect(m_renderer, &ring);
        SDL_Rect r2{ring.x - 3, ring.y - 3, ring.w + 6, ring.h + 6};
        SDL_SetRenderDrawColor(m_renderer, 0, 220, 255, 80);
        SDL_RenderDrawRect(m_renderer, &r2);
    }
}
