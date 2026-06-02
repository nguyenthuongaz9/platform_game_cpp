#include "core/input_handler.h"

InputHandler& InputHandler::instance() {
    static InputHandler s_instance;
    return s_instance;
}

void InputHandler::update() {
    // Drain all pending events this frame. SDL_PollEvent also pumps the event
    // queue, which is what refreshes the keyboard-state array below.
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                m_quit = true;
                break;
            case SDL_KEYDOWN:
                if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
                    m_quit = true;
                }
                break;
            default:
                break;
        }
    }

    int n = 0;
    const Uint8* state = SDL_GetKeyboardState(&n);
    m_prev = m_curr;                       // last frame's snapshot
    m_curr.assign(state, state + n);       // this frame's snapshot
    if (m_prev.size() != m_curr.size()) {
        m_prev.assign(m_curr.size(), 0);   // first frame: nothing was pressed
    }
}

bool InputHandler::isKeyDown(SDL_Scancode key) const {
    const size_t k = static_cast<size_t>(key);
    return k < m_curr.size() && m_curr[k] != 0;
}

bool InputHandler::isKeyPressed(SDL_Scancode key) const {
    const size_t k = static_cast<size_t>(key);
    return k < m_curr.size() && m_curr[k] != 0 &&
           (k >= m_prev.size() || m_prev[k] == 0);
}
