#include <SDL3/SDL.h>
#include <SDL2/SDL_video.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_oldnames.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <cstdlib>
#include <iterator>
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

#define APPNAME             "solv_explorer"
#define SCREEN_H            960
#define SCREEN_W            1280
#define VERTEX_BUFFER_SIZE  (SCREEN_W * SCREEN_H * 6)

namespace solv_explorer {

    /* draw()
     *
     * iteratively draw the content of vertex buffer in the main game window using GPU
     *
     * args:
     *  gpu - pointer to SDL representation of GPU device
     *  cmdbuf - buffer containing GPU commands
     *  gpu_buffer - buffer containing vertices, indices, indirect draw commands, and general compute data
     *  gpu_transfer_buffer - intermediary buffer for data transfer between CPU and GPU
     *  win - pointer to SDL representation of window
     *  texture - pointer to SDL representation of texture
     *  vb - buffer with vertices to be drawn in the main game window
     *  ticks - number of milliseconds that have elapsed since the SDL library initialization
     *
     * returns: true if successful, flase if err
     **/
    bool draw(SDL_GPUDevice* gpu,
              SDL_GPUCommandBuffer* cmdbuf,
              SDL_GPUBuffer* gpu_buffer,
              SDL_GPUTransferBuffer* gpu_transfer_buffer,
              SDL_Window* win,
              SDL_GPUTexture* texture,
              SDL_Vertex* vb,
              Uint64 ticks) {

        /* reserve the window for the gpu */
        if (!SDL_ClaimWindowForGPUDevice(gpu, win)) {
            debugp("%s", SDL_GetError());
            return false;
        }

        /* map the transfer buffer into application address space */
        void* mapped_buffer = SDL_MapGPUTransferBuffer(gpu, gpu_transfer_buffer, true);
        if(!mapped_buffer) {
            debugp("%s", SDL_GetError());
            return false;
        }
        std::memcpy(mapped_buffer, vb, VERTEX_BUFFER_SIZE);
        SDL_UnmapGPUTransferBuffer(gpu, gpu_transfer_buffer);

        /* get the command buffer for the gpu */
        cmdbuf = SDL_AcquireGPUCommandBuffer(gpu);
        if(!cmdbuf) {
            debugp("%s", SDL_GetError());
            return false;
        }

        /* copy the buffer content to gpu memory */
        SDL_GPUCopyPass* copy_pass = SDL_BeginGPUCopyPass(cmdbuf);
        if(!copy_pass) {
            debugp("%s", SDL_GetError());
            return false;
        }

        SDL_UploadToGPUBuffer(copy_pass,
                              new SDL_GPUTransferBufferLocation{
                                .transfer_buffer = gpu_transfer_buffer,
                                .offset = 0
                              },
                              new SDL_GPUBufferRegion{
                                .buffer = gpu_buffer,
                                .offset = 0,
                                .size = VERTEX_BUFFER_SIZE
                              }, true);
        SDL_EndGPUCopyPass(copy_pass);

        /* block the thread until swapchain texture is available for acquisition and then acquire it */
        if(!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, win, &texture, 0, 0)){
            debugp("%s", SDL_GetError());
            return false;
        }

        SDL_GPUColorTargetInfo default_bg = {
            .texture = texture,
            .clear_color = {0.106f, 0.118f, 0.122f, 1.0f},
            .load_op = SDL_GPU_LOADOP_CLEAR,
            .store_op = SDL_GPU_STOREOP_STORE,
            .cycle = true
        };

        SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(cmdbuf, &default_bg, 1, 0);
        if(!render_pass) {
            debugp("%s", SDL_GetError());
            return false;
        }
        SDL_EndGPURenderPass(render_pass);

        if (!SDL_SubmitGPUCommandBuffer(cmdbuf)) {
            debugp("%s", SDL_GetError());
            return false;
        }

        return true;
    }

}

int main(int argc, char *argv[])
{
    SDL_GPUDevice* gpu;
    SDL_GPUCommandBuffer* cmdbuf;
    SDL_GPUBuffer* gpu_buffer;
    SDL_GPUTransferBuffer* gpu_transfer_buffer;
    SDL_Window* win;
    SDL_GPUTexture* texture;
    SDL_Vertex* vb;

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        debugp("%s", SDL_GetError());
        return -1;
    }

    win = SDL_CreateWindow(APPNAME, SCREEN_W, SCREEN_H, (SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_BORDERLESS | SDL_WINDOW_VULKAN));
    if(!win) {
        debugp("%s", SDL_GetError());
        return -1;
    }
    SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

    vb = new SDL_Vertex[SCREEN_W * SCREEN_H];

    gpu = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL, false, 0);
    if(!gpu) {
        debugp("%s", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_free(vb);
        SDL_Quit();
        return -1;
    }

    gpu_buffer = SDL_CreateGPUBuffer(gpu, new SDL_GPUBufferCreateInfo{
                .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
                .size = VERTEX_BUFFER_SIZE,
                .props = 0
            });
    if(!gpu_buffer) {
        debugp("%s", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_DestroyGPUDevice(gpu);
        SDL_free(vb);
        SDL_Quit();
        return -1;
    }

    gpu_transfer_buffer = SDL_CreateGPUTransferBuffer(gpu, new SDL_GPUTransferBufferCreateInfo{
                .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
                .size = VERTEX_BUFFER_SIZE,
                .props = 0
            });
    if(!gpu_transfer_buffer) {
        debugp("%s", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_DestroyGPUDevice(gpu);
        SDL_free(gpu_buffer);
        SDL_free(vb);
        SDL_Quit();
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
        run &= solv_explorer::draw(gpu, cmdbuf, gpu_buffer, gpu_transfer_buffer, win, texture, vb, SDL_GetTicks());
    }

    SDL_ReleaseGPUTransferBuffer(gpu, gpu_transfer_buffer);
    SDL_ReleaseWindowFromGPUDevice(gpu, win);
    SDL_DestroyGPUDevice(gpu);
    SDL_DestroyWindow(win);
    SDL_free(texture);
    SDL_free(vb);
    SDL_free(cmdbuf);
    SDL_free(gpu_buffer);

    SDL_Quit();

    return 0;
}
