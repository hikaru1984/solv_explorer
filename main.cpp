#include <SDL3/SDL.h>
#include <SDL2/SDL_video.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_video.h>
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
SDL_GPUDevice* gpu;
SDL_GPUCommandBuffer* cmdbuf;
SDL_GPUTexture* texture;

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
    win = SDL_CreateWindow(APPNAME, SCREEN_W, SCREEN_H, (SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_BORDERLESS | SDL_WINDOW_OPENGL | SDL_WINDOW_VULKAN));
    if(!win) {
        debugp("%s", SDL_GetError());
        return -1;
    }

    gpu = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL, false, 0);
    if(!gpu) {
        debugp("%s", SDL_GetError());
        return -1;
    }

    cmdbuf = SDL_AcquireGPUCommandBuffer(gpu);
    if(!cmdbuf) {
        debugp("%s", SDL_GetError());
        return -1;
    }

    if(!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, win, &texture, 0, 0))
    {
        debugp("%s", SDL_GetError());
        return -1;
    }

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

    SDL_ReleaseWindowFromGPUDevice(gpu, win);
    SDL_DestroyGPUDevice(gpu);
    SDL_DestroyWindow(win);

    SDL_Quit();

    return 0;
}
