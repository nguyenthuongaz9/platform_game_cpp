#include "entities/game_object.h"
#include "core/camera.h"
#include "graphics/texture_manager.h"
#include "world/tile_map.h"

#include <algorithm>

GameObject::GameObject(SDL_Renderer* renderer, float x, float y)
    : m_xpos(x), m_ypos(y), m_width(0), m_height(0),
      m_renderer(renderer), m_animator(renderer), m_flip(SDL_FLIP_NONE) {}

void GameObject::update(float deltaMs) {
    if (m_invulnMs > 0.0f) {
        m_invulnMs -= deltaMs;
        if (m_invulnMs < 0.0f) {
            m_invulnMs = 0.0f;
        }
    }
    m_animator.update(deltaMs);
}

SDL_Rect GameObject::hitbox() const {
    return SDL_Rect{
        static_cast<int>(m_xpos) + m_hitInsetX,
        static_cast<int>(m_ypos) + m_hitInsetTop,
        m_width - 2 * m_hitInsetX,
        m_height - m_hitInsetTop - m_hitInsetBottom
    };
}

void GameObject::takeDamage(int amount) {
    if (amount <= 0 || m_dead || m_invulnMs > 0.0f) {
        return;
    }
    m_health -= amount;
    if (m_health <= 0) {
        m_health = 0;
        m_dead = true;
    } else {
        m_invulnMs = m_hitInvulnMs; // i-frames so one swing lands one hit
    }
}

void GameObject::resolveHorizontal(float dx) {
    m_xpos += dx;
    if (m_world == nullptr) {
        return;
    }
    SDL_Rect box = hitbox();
    if (!m_world->rectCollides(box)) {
        return;
    }
    const int tile = TileMap::kTileDraw;
    if (dx > 0.0f) {
        const int col = (box.x + box.w - 1) / tile;   // wall column to the right
        m_xpos = static_cast<float>(col * tile - box.w - m_hitInsetX);
    } else if (dx < 0.0f) {
        const int col = box.x / tile;                 // wall column to the left
        m_xpos = static_cast<float>((col + 1) * tile - m_hitInsetX);
    }
    m_velocity.x = 0.0f;
}

void GameObject::resolveVertical(float dy) {
    m_ypos += dy;
    if (m_world == nullptr) {
        return;
    }
    SDL_Rect box = hitbox();
    if (!m_world->rectCollides(box)) {
        return;
    }
    const int tile = TileMap::kTileDraw;
    if (dy > 0.0f) {
        const int row = (box.y + box.h - 1) / tile;   // floor row below
        m_ypos = static_cast<float>(row * tile - box.h - m_hitInsetTop);
    } else if (dy < 0.0f) {
        const int row = box.y / tile;                 // ceiling row above
        m_ypos = static_cast<float>((row + 1) * tile - m_hitInsetTop);
    }
    m_velocity.y = 0.0f;
}

void GameObject::updateGrounded() {
    m_grounded = false;
    if (m_world == nullptr) {
        return;
    }
    // Probe a 1px strip just below the feet. Resting flush on a tile boundary
    // means the body box doesn't itself overlap solid ground, so test below it
    // rather than relying on penetration (avoids ground flicker / fall-through).
    const SDL_Rect box = hitbox();
    const SDL_Rect probe{box.x + 2, box.y + box.h, box.w - 4, 1};
    if (m_velocity.y >= 0.0f && m_world->rectCollides(probe)) {
        m_grounded = true;
        m_velocity.y = 0.0f;
        const int tile = TileMap::kTileDraw;
        const int floorTop = ((box.y + box.h) / tile) * tile;
        m_ypos = static_cast<float>(floorTop - box.h - m_hitInsetTop);
    }
}

void GameObject::moveAndCollide(float dt) {
    m_velocity.y += m_gravity * dt;
    m_velocity.y = std::min(m_velocity.y, m_maxFall);

    // Resolve each axis independently so a wall doesn't cancel vertical motion.
    resolveHorizontal(m_velocity.x * dt);
    resolveVertical(m_velocity.y * dt);
    updateGrounded();
}

void GameObject::render() {
    SDL_Texture* tex = m_animator.texture();
    if (tex == nullptr) {
        return;
    }

    const Camera& cam = Camera::instance();
    SDL_Rect src = m_animator.frameRect();
    SDL_Rect dest{
        static_cast<int>(m_xpos) - cam.x(),
        static_cast<int>(m_ypos) - cam.y(),
        m_width,
        m_height
    };

    // Flash (skip every other frame band) while invulnerable for hit feedback.
    if (m_invulnMs > 0.0f && (static_cast<int>(m_invulnMs / 80.0f) % 2) == 0) {
        return;
    }

    // Apply the per-entity colour tint, draw, then restore.
    const bool tinted = (m_tint.r != 255 || m_tint.g != 255 || m_tint.b != 255);
    if (tinted) SDL_SetTextureColorMod(tex, m_tint.r, m_tint.g, m_tint.b);
    TextureManager::draw(tex, src, dest, m_renderer, m_flip);
    if (tinted) SDL_SetTextureColorMod(tex, 255, 255, 255);
}
