#ifndef COLLISION_H
#define COLLISION_H

#include <SDL.h>

/**
 * @brief Axis-aligned bounding-box helpers.
 *
 * Kept dependency-free (only SDL_Rect) so both the physics resolver and the
 * upcoming combat hitbox system (Milestone 3) can share one overlap test.
 */
namespace Collision {

/// True if the two rectangles overlap (touching edges do NOT count as overlap).
inline bool aabb(const SDL_Rect& a, const SDL_Rect& b) {
    return a.x < b.x + b.w &&
           a.x + a.w > b.x &&
           a.y < b.y + b.h &&
           a.y + a.h > b.y;
}

} // namespace Collision

#endif
