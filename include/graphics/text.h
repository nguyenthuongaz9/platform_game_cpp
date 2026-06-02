#ifndef TEXT_H
#define TEXT_H

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

/**
 * @brief Thin RAII wrapper around a TTF_Font for drawing UI/HUD strings.
 *
 * Owns one font at a fixed point size and frees it on destruction. draw()
 * renders a string to a temporary texture each call — fine for the handful of
 * HUD/menu strings drawn per frame. If the font fails to load, ok() is false
 * and draw() is a no-op, so callers degrade gracefully rather than crash.
 */
class Text {
public:
    Text() = default;
    ~Text();
    Text(const Text&) = delete;
    Text& operator=(const Text&) = delete;

    bool load(const std::string& path, int ptSize);
    bool ok() const { return m_font != nullptr; }

    /// Free the font now (call before TTF_Quit). Safe to call repeatedly.
    void close();

    /// Draw @p s at (x, y). If @p centerX, x is the horizontal centre instead.
    void draw(SDL_Renderer* r, const std::string& s, int x, int y,
              SDL_Color color, bool centerX = false) const;

private:
    TTF_Font* m_font = nullptr;
};

#endif
