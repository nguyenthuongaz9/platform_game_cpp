#include "entities/player.h"
#include "core/input_handler.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr int kFrameW = 48;
constexpr int kFrameH = 48;
constexpr int kScale = 2;
const std::string kPlayerDir = "assets/characters/player/";

// Movement tuning (pixels and seconds).
constexpr float kMoveSpeed = 240.0f;
constexpr float kAccel     = 2200.0f;
constexpr float kFriction  = 2000.0f;
constexpr float kJumpVel   = -820.0f;
constexpr int   kMaxJumps  = 2;

// Combat tuning.
constexpr float kAttackActive   = 220.0f;
constexpr float kAttackCooldown = 360.0f;
constexpr int   kAttackReach    = 46;
} // namespace

Player::Player(SDL_Renderer* renderer, float x, float y)
    : GameObject(renderer, x, y), m_moveDir(0), m_wantJump(false),
      m_jumpHeldPrev(false), m_wantAttack(false),
      m_jumpsLeft(kMaxJumps), m_doubleJumping(false),
      m_attackActiveMs(0.0f), m_attackCooldownMs(0.0f) {
    m_width = kFrameW * kScale;
    m_height = kFrameH * kScale;
    m_maxHealth = 100;
    m_health = 100;
    m_hitInvulnMs = 800.0f;
    m_gravity = 2000.0f;
    m_maxFall = 1400.0f;

    m_hitInsetX = 30;
    m_hitInsetTop = 18;
    m_hitInsetBottom = 6;

    m_animator.add("idle",   kPlayerDir + "Biker_idle.png",    4, kFrameW, kFrameH, 120);
    m_animator.add("run",    kPlayerDir + "Biker_run.png",     6, kFrameW, kFrameH, 90);
    m_animator.add("jump",   kPlayerDir + "Biker_jump.png",    4, kFrameW, kFrameH, 120);
    m_animator.add("attack", kPlayerDir + "Biker_attack1.png", 6, kFrameW, kFrameH, 36, false);
    m_animator.add("hurt",   kPlayerDir + "Biker_hurt.png",    2, kFrameW, kFrameH, 120, false);
    m_animator.add("doublejump", kPlayerDir + "Biker_doublejump.png", 6, kFrameW, kFrameH, 70, false);
    m_animator.play("idle");
}

void Player::reset(float x, float y) {
    m_xpos = x;
    m_ypos = y;
    m_velocity.zero();
    m_health = m_maxHealth;
    m_dead = false;
    m_invulnMs = 0.0f;
    m_attackActiveMs = 0.0f;
    m_attackCooldownMs = 0.0f;
    m_grounded = false;
    m_jumpsLeft = kMaxJumps;
    m_doubleJumping = false;
    m_animator.play("idle", true);
}

void Player::handleInput() {
    const InputHandler& in = InputHandler::instance();

    m_moveDir = 0;
    if (in.isKeyDown(SDL_SCANCODE_A) || in.isKeyDown(SDL_SCANCODE_LEFT)) {
        m_moveDir = -1;
    } else if (in.isKeyDown(SDL_SCANCODE_D) || in.isKeyDown(SDL_SCANCODE_RIGHT)) {
        m_moveDir = 1;
    }

    if (in.isKeyPressed(SDL_SCANCODE_J) || in.isKeyPressed(SDL_SCANCODE_LCTRL)) {
        m_wantAttack = true;
    }

    const bool jumpHeld = in.isKeyDown(SDL_SCANCODE_SPACE) ||
                          in.isKeyDown(SDL_SCANCODE_W) ||
                          in.isKeyDown(SDL_SCANCODE_UP);
    if (jumpHeld && !m_jumpHeldPrev) {
        m_wantJump = true;
    }
    m_jumpHeldPrev = jumpHeld;
}

void Player::startAttack() {
    m_attackActiveMs = kAttackActive;
    m_attackCooldownMs = kAttackCooldown;
    m_animator.play("attack", true);
}

SDL_Rect Player::attackBox() const {
    const SDL_Rect body = hitbox();
    SDL_Rect box{0, body.y + 6, kAttackReach, body.h - 12};
    box.x = (m_flip == SDL_FLIP_HORIZONTAL) ? body.x - kAttackReach : body.x + body.w;
    return box;
}

void Player::update(float deltaMs) {
    const float dt = deltaMs / 1000.0f;

    if (m_attackCooldownMs > 0.0f) m_attackCooldownMs -= deltaMs;
    if (m_attackActiveMs > 0.0f)   m_attackActiveMs -= deltaMs;

    if (m_wantAttack && m_attackCooldownMs <= 0.0f) {
        startAttack();
    }
    m_wantAttack = false;

    if (m_moveDir != 0) {
        m_velocity.x += m_moveDir * kAccel * dt;
        m_velocity.x = std::clamp(m_velocity.x, -kMoveSpeed, kMoveSpeed);
        m_flip = (m_moveDir < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    } else if (m_velocity.x != 0.0f) {
        const float drop = kFriction * dt;
        m_velocity.x = (std::fabs(m_velocity.x) <= drop)
                           ? 0.0f
                           : m_velocity.x - std::copysign(drop, m_velocity.x);
    }

    if (m_wantJump && m_jumpsLeft > 0) {
        m_velocity.y = kJumpVel;
        --m_jumpsLeft;
        m_doubleJumping = !m_grounded;
        m_grounded = false;
        if (m_doubleJumping) m_animator.play("doublejump", true);
    }
    m_wantJump = false;

    moveAndCollide(dt);

    if (m_grounded) {
        m_jumpsLeft = kMaxJumps;
        m_doubleJumping = false;
    }

    updateAnimation();
    GameObject::update(deltaMs);
}

void Player::updateAnimation() {
    if (m_attackActiveMs > 0.0f) {
        m_animator.play("attack");
    } else if (!m_grounded) {
        m_animator.play(m_doubleJumping ? "doublejump" : "jump");
    } else if (std::fabs(m_velocity.x) > 5.0f) {
        m_animator.play("run");
    } else {
        m_animator.play("idle");
    }
}
