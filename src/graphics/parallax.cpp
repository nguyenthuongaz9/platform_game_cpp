#include "graphics/parallax.h"
#include "graphics/texture_manager.h"

int Parallax::load(const std::string& dir, SDL_Renderer* renderer, int count) {
    clear();
    for (int i = 1; i <= count; ++i) {
        const std::string path = dir + "/" + std::to_string(i) + ".png";
        SDL_Texture* tex = TextureManager::loadTexture(path.c_str(), renderer);
        if (tex == nullptr) {
            break; // stop at the first missing layer
        }
        m_layers.emplace_back(tex, SDL_DestroyTexture);
    }
    return static_cast<int>(m_layers.size());
}

void Parallax::clear() {
    m_layers.clear();
}

void Parallax::render(SDL_Renderer* renderer, int cameraX, int viewW, int viewH) const {
    const int n = static_cast<int>(m_layers.size());
    for (int i = 0; i < n; ++i) {
        SDL_Texture* tex = m_layers[i].get();
        int tw = 0, th = 0;
        SDL_QueryTexture(tex, nullptr, nullptr, &tw, &th);
        if (tw <= 0 || th <= 0) {
            continue;
        }

        // Scale the layer to fill the viewport height.
        const float scale = static_cast<float>(viewH) / th;
        const int dw = static_cast<int>(tw * scale);
        const int dh = viewH;

        // Layer 0 (sky) is nearly static; nearer layers scroll faster.
        const float factor = (n > 1) ? (0.15f + 0.55f * (static_cast<float>(i) / (n - 1))) : 0.3f;
        int offset = static_cast<int>(cameraX * factor) % dw;
        if (offset < 0) offset += dw;

        // Tile horizontally from one tile-width left until the viewport is covered.
        for (int x = -offset; x < viewW; x += dw) {
            SDL_Rect dst{x, 0, dw, dh};
            SDL_RenderCopy(renderer, tex, nullptr, &dst);
        }
    }
}
