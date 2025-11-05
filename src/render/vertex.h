#pragma once

#include <types.h>

namespace gameoff
{
    struct Vertex
    {
        f32 x, y, z;  // position (screen or world space)
        u8 r, g, b, a;  // color
    };
}
