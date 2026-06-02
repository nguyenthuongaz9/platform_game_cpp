#ifndef TEXTUREMANAGER_H
#define TEXTUREMANAGER_H

#include <SDL.h>
#include <SDL_image.h>
#include <iostream>

class TextureManager {
public:
    static SDL_Texture* loadTexture(const char* fileName, SDL_Renderer* renderer);
    static void draw(SDL_Texture* tex, SDL_Rect src, SDL_Rect dest, SDL_Renderer* renderer, SDL_RendererFlip flip = SDL_FLIP_NONE);
};

#endif
