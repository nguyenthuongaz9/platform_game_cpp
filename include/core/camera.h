#ifndef CAMERA_H
#define CAMERA_H

#include <SDL.h>

/**
 * @brief A simple follow camera (singleton).
 *
 * Holds a world-space offset that render code subtracts to convert world
 * coordinates to screen coordinates. It tracks a target rect (the player) and
 * clamps itself so it never scrolls past the edges of the map.
 */
class Camera {
public:
    static Camera& instance();

    /// Configure the visible viewport (window) size in pixels.
    void setViewport(int width, int height);

    /// Configure the full map size in pixels (clamp bounds).
    void setMapSize(int width, int height);

    /// Centre the camera on @p target, then clamp to the map bounds.
    void follow(const SDL_Rect& target);

    int x() const { return m_x; }
    int y() const { return m_y; }
    int viewW() const { return m_viewW; }
    int viewH() const { return m_viewH; }

private:
    Camera() = default;
    Camera(const Camera&) = delete;
    Camera& operator=(const Camera&) = delete;

    int m_x = 0;
    int m_y = 0;
    int m_viewW = 800;
    int m_viewH = 640;
    int m_mapW = 800;
    int m_mapH = 640;
};

#endif
