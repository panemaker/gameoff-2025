#pragma once

#include <SDL3/SDL.h>

namespace gameoff
{
    struct App
    {
        App();
        ~App();
        App(const App&) = delete;
        App& operator=(const App&) = delete;
        App(App&&) = delete;
        App& operator=(App&&) = delete;

        void Run();

        SDL_Window* m_Window = nullptr;
        SDL_GPUDevice* m_GpuDevice = nullptr;
        bool m_ShowDemoWindow = false;
    };
}