#ifndef TRAP_H
#define TRAP_H

#include <SDL.h>

/**
 * @brief A static electric-pillar hazard in the boss arena.
 *
 * Occupies a fixed world rectangle. It is NOT solid: entities pass through it.
 * The Game uses its rect to (a) stun the Boss when it charges in — dropping the
 * boss's shield — and (b) shock the player on contact. Purely a hazard zone;
 * it owns no textures and renders as an animated neon pillar.
 */
class Trap {
public:
    Trap(int x, int y, int w, int h);

    void update(float deltaMs);
    void render(SDL_Renderer* renderer) const;

    const SDL_Rect& rect() const { return m_rect; }

private:
    SDL_Rect m_rect;
    float m_t; ///< Animation phase for the arcs.
};

#endif
