#ifndef ANIMATION_H
#define ANIMATION_H

#include <SDL.h>

/**
 * @brief A single animation clip.
 *
 * Describes a horizontal strip of equally-sized frames packed into one
 * texture (the layout used by the character sprite sheets in assets/). The
 * texture itself is owned by the Animator that holds the clip; this struct
 * only references it.
 */
struct Animation {
    SDL_Texture* texture = nullptr; ///< Non-owning view; owned by the Animator.
    int frameCount = 1;             ///< Number of frames in the strip.
    int frameWidth = 0;             ///< Width of one frame, in source pixels.
    int frameHeight = 0;            ///< Height of one frame, in source pixels.
    int frameTimeMs = 100;          ///< How long each frame is shown.
    bool loop = true;               ///< Restart at the end, or hold the last frame.
};

#endif
