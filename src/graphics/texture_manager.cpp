#include "graphics/texture_manager.h"

SDL_Texture* TextureManager::loadTexture(const char* fileName, SDL_Renderer* renderer) {
    SDL_Surface* tempSurface = IMG_Load(fileName);
    if (tempSurface == nullptr) {
        std::cerr << "Failed to load surface: " << IMG_GetError() << std::endl;
        return nullptr;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, tempSurface);
    SDL_FreeSurface(tempSurface);

    return tex;
}

void TextureManager::draw(SDL_Texture* tex, SDL_Rect src, SDL_Rect dest, SDL_Renderer* renderer, SDL_RendererFlip flip) {
    SDL_RenderCopyEx(renderer, tex, &src, &dest, 0, NULL, flip);
}
