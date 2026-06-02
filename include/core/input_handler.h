#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include <SDL.h>
#include <vector>

/**
 * @brief Centralized keyboard input (singleton).
 *
 * Game pumps the SDL event queue once per frame via update(); entities then
 * query live key state through the singleton. Keeps both the current and the
 * previous frame's keyboard snapshot so callers can ask for either a held key
 * (isKeyDown) or a just-pressed edge (isKeyPressed, e.g. jump / menu select).
 */
class InputHandler {
public:
    static InputHandler& instance();

    /// Drain the SDL event queue and refresh the keyboard snapshots.
    void update();

    bool isKeyDown(SDL_Scancode key) const;     ///< Held this frame.
    bool isKeyPressed(SDL_Scancode key) const;  ///< Down now, up last frame.
    bool isQuit() const { return m_quit; }       ///< Window close or Escape.

private:
    InputHandler() = default;
    InputHandler(const InputHandler&) = delete;
    InputHandler& operator=(const InputHandler&) = delete;

    std::vector<Uint8> m_curr; ///< This frame's key states.
    std::vector<Uint8> m_prev; ///< Last frame's key states.
    bool m_quit = false;
};

#endif
