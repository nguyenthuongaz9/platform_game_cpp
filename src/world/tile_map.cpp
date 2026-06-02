#include "world/tile_map.h"
#include "core/camera.h"
#include "graphics/texture_manager.h"

#include <algorithm>
#include <fstream>
#include <sstream>

TileMap::TileMap() : m_tileset(nullptr, SDL_DestroyTexture) {}

bool TileMap::load(const std::string& csvPath) {
    std::ifstream file(csvPath);
    if (!file.is_open()) {
        std::cerr << "TileMap: cannot open level '" << csvPath << "'" << std::endl;
        return false;
    }

    m_grid.clear();
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }
        std::vector<int> row;
        std::stringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) {
            row.push_back(std::stoi(cell));
        }
        m_grid.push_back(std::move(row));
    }

    m_rows = static_cast<int>(m_grid.size());
    m_cols = m_rows > 0 ? static_cast<int>(m_grid[0].size()) : 0;

    if (m_rows == 0 || m_cols == 0) {
        std::cerr << "TileMap: level '" << csvPath << "' is empty" << std::endl;
        return false;
    }
    return true;
}

bool TileMap::loadTexture(const std::string& tilesetPath, SDL_Renderer* renderer) {
    SDL_Texture* tex = TextureManager::loadTexture(tilesetPath.c_str(), renderer);
    if (tex == nullptr) {
        return false;
    }
    m_tileset.reset(tex);

    int w = 0, h = 0;
    SDL_QueryTexture(tex, nullptr, nullptr, &w, &h);
    m_tilesetCols = (w > 0) ? (w / kTileSrc) : 1;
    return true;
}

bool TileMap::isSolid(int col, int row) const {
    // Treat out-of-bounds as solid so entities cannot leave the level.
    if (row < 0 || row >= m_rows || col < 0 || col >= m_cols) {
        return true;
    }
    return m_grid[row][col] != 0;
}

bool TileMap::rectCollides(const SDL_Rect& r) const {
    // Only test the band of tiles the rect could touch.
    const int left   = r.x / kTileDraw;
    const int right  = (r.x + r.w - 1) / kTileDraw;
    const int top    = r.y / kTileDraw;
    const int bottom = (r.y + r.h - 1) / kTileDraw;

    for (int row = top; row <= bottom; ++row) {
        for (int col = left; col <= right; ++col) {
            if (isSolid(col, row)) {
                return true;
            }
        }
    }
    return false;
}

namespace {
struct TileStyle { SDL_Color body; SDL_Color top; };

// Readable neon-on-steel blocks so the player can always tell what is solid.
TileStyle styleFor(int value) {
    switch (value) {
        case 3:  return {{26, 28, 44, 255},  {90, 100, 140, 255}};  // wall (dim edge)
        case 5:  return {{58, 36, 70, 255},  {255, 95, 170, 255}};  // platform (pink top)
        default: return {{38, 44, 66, 255},  {0, 230, 200, 255}};   // ground (cyan top)
    }
}
} // namespace

void TileMap::render(SDL_Renderer* renderer) const {
    const Camera& cam = Camera::instance();
    const int camX = cam.x();
    const int camY = cam.y();

    // Cull to the visible tile range (+1 tile margin for partial tiles).
    const int firstCol = std::max(0, camX / kTileDraw);
    const int firstRow = std::max(0, camY / kTileDraw);
    const int lastCol  = std::min(m_cols - 1, (camX + cam.viewW()) / kTileDraw + 1);
    const int lastRow  = std::min(m_rows - 1, (camY + cam.viewH()) / kTileDraw + 1);

    for (int row = firstRow; row <= lastRow; ++row) {
        for (int col = firstCol; col <= lastCol; ++col) {
            const int value = m_grid[row][col];
            if (value == 0) {
                continue;
            }
            const int x = col * kTileDraw - camX;
            const int y = row * kTileDraw - camY;
            const TileStyle s = styleFor(value);

            SDL_Rect body{x, y, kTileDraw, kTileDraw};
            SDL_SetRenderDrawColor(renderer, s.body.r, s.body.g, s.body.b, 255);
            SDL_RenderFillRect(renderer, &body);

            // Bright cap only where the top is exposed (open tile above).
            const bool exposedTop = (row == 0) || (m_grid[row - 1][col] == 0);
            if (exposedTop) {
                SDL_Rect cap{x, y, kTileDraw, 6};
                SDL_SetRenderDrawColor(renderer, s.top.r, s.top.g, s.top.b, 255);
                SDL_RenderFillRect(renderer, &cap);
            }

            // Subtle inset border for definition.
            SDL_SetRenderDrawColor(renderer, 12, 12, 20, 90);
            SDL_RenderDrawRect(renderer, &body);
        }
    }
}
