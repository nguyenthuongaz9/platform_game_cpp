#ifndef ANIMATOR_H
#define ANIMATOR_H

#include "graphics/animation.h"
#include <SDL.h>
#include <map>
#include <memory>
#include <string>

/**
 * @brief Owns a set of named animation clips and plays one at a time.
 *
 * Each clip is loaded from a sprite-strip PNG and cut into frames on the fly.
 * The Animator owns every loaded texture and releases it automatically, so no
 * manual SDL_DestroyTexture calls are needed by callers.
 */
class Animator {
public:
    explicit Animator(SDL_Renderer* renderer);

    /**
     * @brief Load a sprite-strip PNG and register it under @p name.
     * @return false if the texture failed to load.
     * The first clip added becomes the active animation by default.
     */
    bool add(const std::string& name, const std::string& file,
             int frameCount, int frameWidth, int frameHeight,
             int frameTimeMs = 100, bool loop = true);

    /**
     * @brief Switch the active animation.
     * @param restart If false and @p name is already playing, the current
     *                frame/timer is preserved (prevents run-cycle stutter).
     */
    void play(const std::string& name, bool restart = false);

    /// Advance the active clip by @p deltaMs milliseconds.
    void update(float deltaMs);

    SDL_Texture* texture() const;       ///< Active clip's texture (or nullptr).
    SDL_Rect frameRect() const;         ///< Source rect of the current frame.
    const std::string& current() const { return m_current; }
    bool finished() const { return m_finished; } ///< True once a non-looping clip ends.

private:
    // SDL_Texture must be released with SDL_DestroyTexture; a unique_ptr with a
    // function-pointer deleter keeps ownership RAII-clean (no raw delete).
    using TexturePtr = std::unique_ptr<SDL_Texture, void (*)(SDL_Texture*)>;

    SDL_Renderer* m_renderer;
    std::map<std::string, TexturePtr> m_textures;   ///< Owns the textures.
    std::map<std::string, Animation> m_animations;   ///< Clip metadata by name.
    std::string m_current;
    int m_currentFrame = 0;
    float m_elapsedMs = 0.0f;
    bool m_finished = false;
};

#endif
