#pragma once

#include <SDL3/SDL.h>

namespace gameoff
{
    struct Triangle
    {
        std::array<SDL_FPoint, 3> m_Points;
        SDL_Color m_Color;
    };
}
