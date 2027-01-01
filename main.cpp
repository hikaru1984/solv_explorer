#include <SDL3/SDL.h>
#include <SDL2/SDL_video.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <math.h>
#include <stdlib.h>
#include <cstring>
#include <cstdio>

static char errmsg[255] = {0}; 
static char msg[512] = {0};

#ifdef DEBUG
#define debugp(...) { std::memset(errmsg, 0, 255);             \
                      std::memset(msg, 0, 512);                \
                      std::snprintf(errmsg, 255, __VA_ARGS__); \
                      std::snprintf(msg, 512, "%s:%d %s: %s", __FILE__, __LINE__, __PRETTY_FUNCTION__, errmsg); \
                      std::fprintf(stderr, "%s\n", msg); }
#else
#define debugp(...) { (void) 0; }
#endif

#define APPNAME      "solv_explorer"
#define SCREEN_H     960
#define SCREEN_W     1280

int* fb;
SDL_Window* win;
SDL_Renderer* renderer;
SDL_GPUDevice* gpu;

namespace solv_explorer {
    void draw(Uint64 ticks)
    {
        (void) 0;
    }
}

int main(int argc, char *argv[])
{

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        debugp("%s", SDL_GetError());
        return -1;
    }

    fb = new int[SCREEN_H * SCREEN_W];
    win = SDL_CreateWindow(APPNAME, SCREEN_W, SCREEN_H,
                           (SDL_WINDOW_BORDERLESS | SDL_WINDOW_OPENGL | SDL_WINDOW_VULKAN));

    SDL_PropertiesID props = SDL_CreateProperties();
    if(!SDL_SetStringProperty(props, "","")) {
        debugp("%s", SDL_GetError());
        return -1;
    }
    renderer = SDL_CreateRendererWithProperties(props);

    SDL_Event e;
    bool run = true;
    while(run) {
        while(SDL_PollEvent(&e)) {
            switch(e.type) {
                case SDL_EVENT_QUIT: {
                    run = false;
                    break;
                }
                case SDL_EVENT_KEY_DOWN: {
                    switch(e.key.scancode) {
                        case SDL_SCANCODE_Q:
                            run = false;
                            break;
                        default:
                            break;
                    }
                    break;
                }
            }
        }
        solv_explorer::draw(SDL_GetTicks());
    }

    SDL_Quit();

    return 0;
}
