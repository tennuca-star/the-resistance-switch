// render_preview.cpp — Captura screenshots 1280x720 reais do código C++ SDL2 (idêntico ao Switch!)
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <cstdio>
#include <string>

#include "ui_gfx.h"
#include "ui_home.h"

static bool saveSurfacePng(SDL_Surface* surf, const std::string& outPath) {
    return IMG_SavePNG(surf, outPath.c_str()) == 0;
}

int main(int argc, char** argv) {
    std::string screen = (argc > 1) ? argv[1] : "home";
    std::string outPath = (argc > 2) ? argv[2] : "/tmp/preview.png";
    bool withSave = (argc > 3) ? (std::string(argv[3]) != "0") : true;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    IMG_Init(IMG_INIT_PNG);

    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surf) { fprintf(stderr, "Surface failed\n"); return 1; }
    g_ren = SDL_CreateSoftwareRenderer(surf);
    if (!g_ren) { fprintf(stderr, "Renderer failed\n"); return 1; }
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);

    g_romfsPrefix = "native/romfs/";
    loadAllFonts();

    drawBackdrop(0.0, 0, false);
    if (screen == "home") {
        renderHomeV16(0.0, 1, withSave, "Rodada 2 · Resistência 1 × 0", "0.9.0",
                      [](int, int, int, int, int) {}, true);
    }
    SDL_RenderPresent(g_ren);

    if (!saveSurfacePng(surf, outPath)) {
        fprintf(stderr, "IMG_SavePNG failed: %s\n", IMG_GetError());
        return 1;
    }
    printf("Saved %s (%dx%d)\n", outPath.c_str(), W, H);
    uiShutdown();
    SDL_DestroyRenderer(g_ren);
    SDL_FreeSurface(surf);
    IMG_Quit();
    SDL_Quit();
    return 0;
}
