#ifndef TILE_MAP_H
#define TILE_MAP_H

#include <SDL.h>
#include <memory>
#include <string>
#include <vector>

/**
 * @brief A grid-based tile world loaded from a CSV level file.
 *
 * CSV format: one row per map row, comma-separated integers.
 *   0   = empty (non-solid, not drawn)
 *   v>0 = solid tile, drawn using tileset frame index (v - 1)
 *
 * Parsing and collision queries (load / isSolid / rectCollides) need no SDL
 * renderer, so they are unit-testable headless. Rendering is a separate step:
 * call loadTexture() once a renderer exists, then render() each frame.
 *
 * The tileset PNG is treated as a grid of @ref kTileSrc -pixel frames; tiles
 * are drawn at @ref kTileDraw pixels (a fixed 2x upscale).
 */
class TileMap {
public:
    static constexpr int kTileSrc = 32;   ///< Source tile size in the tileset PNG.
    static constexpr int kTileDraw = 64;  ///< On-screen tile size (2x upscale).

    TileMap();

    /// Parse a CSV level file. Returns false if the file is missing/empty.
    bool load(const std::string& csvPath);

    /// Load the tileset texture used by render(). Returns false on failure.
    bool loadTexture(const std::string& tilesetPath, SDL_Renderer* renderer);

    /// Draw the tiles intersecting the current camera view.
    void render(SDL_Renderer* renderer) const;

    /// Free the tileset texture now (call before SDL_Quit). Safe if unset.
    void releaseTexture() { m_tileset.reset(); }

    /// Solid test by tile coordinate. Out-of-bounds counts as solid (walls).
    bool isSolid(int col, int row) const;

    /// True if @p worldRect overlaps any solid tile (world-space pixels).
    bool rectCollides(const SDL_Rect& worldRect) const;

    int cols() const { return m_cols; }
    int rows() const { return m_rows; }
    int pixelWidth() const { return m_cols * kTileDraw; }
    int pixelHeight() const { return m_rows * kTileDraw; }

private:
    // SDL_Texture is freed via SDL_DestroyTexture; RAII via unique_ptr deleter.
    using TexturePtr = std::unique_ptr<SDL_Texture, void (*)(SDL_Texture*)>;

    std::vector<std::vector<int>> m_grid; ///< [row][col] tile values.
    int m_cols = 0;
    int m_rows = 0;

    TexturePtr m_tileset;     ///< Owns the tileset texture.
    int m_tilesetCols = 0;    ///< Frames per row in the tileset (for index→x,y).
};

#endif
