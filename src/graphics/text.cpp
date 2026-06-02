#include "graphics/text.h"
#include <iostream>

Text::~Text() {
    close();
}

void Text::close() {
    if (m_font) {
        TTF_CloseFont(m_font);
        m_font = nullptr;
    }
}

bool Text::load(const std::string& path, int ptSize) {
    m_font = TTF_OpenFont(path.c_str(), ptSize);
    if (m_font == nullptr) {
        std::cerr << "Text: failed to open font '" << path << "': "
                  << TTF_GetError() << std::endl;
        return false;
    }
    return true;
}

void Text::draw(SDL_Renderer* r, const std::string& s, int x, int y,
                SDL_Color color, bool centerX) const {
    if (m_font == nullptr || s.empty()) {
        return;
    }
    SDL_Surface* surf = TTF_RenderText_Blended(m_font, s.c_str(), color);
    if (surf == nullptr) {
        return;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(r, surf);
    SDL_Rect dst{x, y, surf->w, surf->h};
    if (centerX) {
        dst.x = x - surf->w / 2;
    }
    SDL_FreeSurface(surf);
    if (tex) {
        SDL_RenderCopy(r, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
}
