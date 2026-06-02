#include "world/trap.h"
#include "core/camera.h"

#include <cmath>

Trap::Trap(int x, int y, int w, int h) : m_rect{x, y, w, h}, m_t(0.0f) {}

void Trap::update(float deltaMs) {
    m_t += deltaMs / 1000.0f;
}

void Trap::render(SDL_Renderer* renderer) const {
    const Camera& cam = Camera::instance();
    const int sx = m_rect.x - cam.x();
    const int sy = m_rect.y - cam.y();

    // Pillar shaft.
    SDL_Rect shaft{sx, sy, m_rect.w, m_rect.h};
    SDL_SetRenderDrawColor(renderer, 30, 34, 52, 255);
    SDL_RenderFillRect(renderer, &shaft);
    SDL_SetRenderDrawColor(renderer, 120, 140, 200, 255);
    SDL_RenderDrawRect(renderer, &shaft);

    // Emitter caps top and bottom.
    SDL_SetRenderDrawColor(renderer, 0, 230, 255, 255);
    SDL_Rect capTop{sx - 4, sy - 6, m_rect.w + 8, 8};
    SDL_Rect capBot{sx - 4, sy + m_rect.h - 2, m_rect.w + 8, 8};
    SDL_RenderFillRect(renderer, &capTop);
    SDL_RenderFillRect(renderer, &capBot);

    // Flickering electric arcs across the shaft.
    const int cx = sx + m_rect.w / 2;
    const int n = m_rect.h / 16;
    const int bright = 150 + static_cast<int>(std::sin(m_t * 18.0f) * 100.0f);
    SDL_SetRenderDrawColor(renderer, 120, 240, 255,
                           static_cast<Uint8>(bright < 0 ? 0 : (bright > 255 ? 255 : bright)));
    for (int i = 0; i < n; ++i) {
        const int yy = sy + 8 + i * 16;
        const int jag = static_cast<int>(std::sin(m_t * 20.0f + i) * (m_rect.w / 2));
        SDL_RenderDrawLine(renderer, cx - jag, yy, cx + jag, yy + 8);
    }
}
