#ifndef HEALTH_ORB_H
#define HEALTH_ORB_H

#include <SDL.h>

/**
 * @brief A health pickup ("cục máu") that can drop when an enemy dies.
 *
 * Bobs in place until the player walks over it, then heals and disappears.
 * Lightweight value type owned by the Game in a vector.
 */
class HealthOrb {
public:
    HealthOrb(float x, float y, int heal = 25);

    void update(float deltaMs);
    void render(SDL_Renderer* renderer) const;

    SDL_Rect box() const;
    bool alive() const { return m_alive; }
    void collect() { m_alive = false; }
    int heal() const { return m_heal; }

private:
    float m_x, m_baseY, m_t;
    bool m_alive;
    int m_heal;
};

#endif
