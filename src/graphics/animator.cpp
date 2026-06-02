#include "graphics/animator.h"
#include "graphics/texture_manager.h"
#include <iostream>

Animator::Animator(SDL_Renderer* renderer) : m_renderer(renderer) {}

bool Animator::add(const std::string& name, const std::string& file,
                   int frameCount, int frameWidth, int frameHeight,
                   int frameTimeMs, bool loop) {
    SDL_Texture* tex = TextureManager::loadTexture(file.c_str(), m_renderer);
    if (tex == nullptr) {
        std::cerr << "Animator: failed to load animation '" << name
                  << "' from " << file << std::endl;
        return false;
    }

    m_textures.emplace(name, TexturePtr(tex, SDL_DestroyTexture));

    Animation anim;
    anim.texture = tex;
    anim.frameCount = (frameCount > 0) ? frameCount : 1;
    anim.frameWidth = frameWidth;
    anim.frameHeight = frameHeight;
    anim.frameTimeMs = frameTimeMs;
    anim.loop = loop;
    m_animations[name] = anim;

    if (m_current.empty()) {
        m_current = name; // first clip added becomes the default
    }
    return true;
}

void Animator::play(const std::string& name, bool restart) {
    if (m_animations.find(name) == m_animations.end()) {
        return; // unknown clip: keep whatever is currently playing
    }
    if (m_current == name && !restart) {
        return; // already playing; don't reset the frame timer
    }
    m_current = name;
    m_currentFrame = 0;
    m_elapsedMs = 0.0f;
    m_finished = false;
}

void Animator::update(float deltaMs) {
    auto it = m_animations.find(m_current);
    if (it == m_animations.end()) {
        return;
    }
    const Animation& a = it->second;
    if (a.frameCount <= 1 || m_finished) {
        return;
    }

    m_elapsedMs += deltaMs;
    while (m_elapsedMs >= a.frameTimeMs) {
        m_elapsedMs -= a.frameTimeMs;
        ++m_currentFrame;
        if (m_currentFrame >= a.frameCount) {
            if (a.loop) {
                m_currentFrame = 0;
            } else {
                m_currentFrame = a.frameCount - 1;
                m_finished = true;
                break;
            }
        }
    }
}

SDL_Texture* Animator::texture() const {
    auto it = m_animations.find(m_current);
    return (it == m_animations.end()) ? nullptr : it->second.texture;
}

SDL_Rect Animator::frameRect() const {
    SDL_Rect r{0, 0, 0, 0};
    auto it = m_animations.find(m_current);
    if (it == m_animations.end()) {
        return r;
    }
    const Animation& a = it->second;
    r.x = m_currentFrame * a.frameWidth;
    r.y = 0;
    r.w = a.frameWidth;
    r.h = a.frameHeight;
    return r;
}
