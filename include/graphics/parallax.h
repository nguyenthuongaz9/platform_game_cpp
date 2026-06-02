#ifndef PARALLAX_H
#define PARALLAX_H

#include <SDL.h>
#include <memory>
#include <string>
#include <vector>

/**
 * @brief A multi-layer scrolling parallax backdrop.
 *
 * Loads layer images (1.png .. 5.png) from a directory — a sky gradient plus
 * progressively nearer hill silhouettes — and scrolls each at its own fraction
 * of the camera, so far layers drift slowly and near layers fast. Layers are
 * scaled to the viewport height and tiled horizontally to cover any width.
 */
class Parallax {
public:
    Parallax() = default;

    /// Load layers <dir>/1.png .. <dir>/<count>.png. Returns layers loaded.
    int load(const std::string& dir, SDL_Renderer* renderer, int count = 5);
    void clear(); ///< Free textures (call before SDL_Quit).

    /// Draw all layers given the camera x and the viewport size.
    void render(SDL_Renderer* renderer, int cameraX, int viewW, int viewH) const;

private:
    using TexturePtr = std::unique_ptr<SDL_Texture, void (*)(SDL_Texture*)>;
    std::vector<TexturePtr> m_layers; ///< Far (0) -> near (n-1).
};

#endif
