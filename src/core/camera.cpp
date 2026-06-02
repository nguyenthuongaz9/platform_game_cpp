#include "core/camera.h"
#include <algorithm>

Camera& Camera::instance() {
    static Camera s_instance;
    return s_instance;
}

void Camera::setViewport(int width, int height) {
    m_viewW = width;
    m_viewH = height;
}

void Camera::setMapSize(int width, int height) {
    m_mapW = width;
    m_mapH = height;
}

void Camera::follow(const SDL_Rect& target) {
    // Centre the viewport on the target's centre.
    m_x = (target.x + target.w / 2) - m_viewW / 2;
    m_y = (target.y + target.h / 2) - m_viewH / 2;

    // Clamp so we never reveal area outside the map. If the map is smaller than
    // the viewport on an axis, pin to 0 (max() guards the negative range).
    const int maxX = std::max(0, m_mapW - m_viewW);
    const int maxY = std::max(0, m_mapH - m_viewH);
    m_x = std::clamp(m_x, 0, maxX);
    m_y = std::clamp(m_y, 0, maxY);
}
