#include "entities/health_orb.h"
#include "core/camera.h"

#include <cmath>

namespace {
constexpr int kSize = 26;
} // namespace

HealthOrb::HealthOrb(float x, float y, int heal)
    : m_x(x), m_baseY(y), m_t(0.0f), m_alive(true), m_heal(heal) {}

void HealthOrb::update(float deltaMs) {
    m_t += deltaMs / 1000.0f;
}

SDL_Rect HealthOrb::box() const {
    const int bob = static_cast<int>(std::sin(m_t * 3.0f) * 5.0f);
    return SDL_Rect{static_cast<int>(m_x), static_cast<int>(m_baseY) + bob, kSize, kSize};
}

void HealthOrb::render(SDL_Renderer* renderer) const {
    if (!m_alive) {
        return;
    }
    const Camera& cam = Camera::instance();
    const SDL_Rect b = box();
    const int sx = b.x - cam.x();
    const int sy = b.y - cam.y();

    // Pulsing glow.
    const int g = 60 + static_cast<int>((std::sin(m_t * 6.0f) + 1.0f) * 40.0f);
    SDL_SetRenderDrawColor(renderer, 255, 60, 80, static_cast<Uint8>(g));
    SDL_Rect glow{sx - 4, sy - 4, kSize + 8, kSize + 8};
    SDL_RenderFillRect(renderer, &glow);

    // Red health cross (a "blood" pickup).
    SDL_SetRenderDrawColor(renderer, 230, 40, 60, 255);
    SDL_Rect v{sx + kSize / 2 - 4, sy + 3, 8, kSize - 6};
    SDL_Rect h{sx + 3, sy + kSize / 2 - 4, kSize - 6, 8};
    SDL_RenderFillRect(renderer, &v);
    SDL_RenderFillRect(renderer, &h);
    SDL_SetRenderDrawColor(renderer, 255, 200, 210, 255);
    SDL_Rect dot{sx + kSize / 2 - 2, sy + kSize / 2 - 2, 4, 4};
    SDL_RenderFillRect(renderer, &dot);
}
