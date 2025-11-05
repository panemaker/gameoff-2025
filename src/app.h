#pragma once

#include <render/renderer.h>
#include <noncopyable.h>
#include <SDL3/SDL.h>
#include <cassert>

namespace gameoff
{
    struct App : public NonCopyable
    {
        App();
        ~App();

        static App& Instance() { assert(s_Instance); return *s_Instance; };

        void Run();

        static App* s_Instance;
        SDL_Window* m_Window = nullptr;
        SDL_GPUDevice* m_GpuDevice = nullptr;
        std::unique_ptr<Renderer> m_Renderer;
        bool m_ShowDemoWindow = true;
    };
}