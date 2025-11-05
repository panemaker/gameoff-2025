set (srcs 
    "render/renderer.cpp"
    "render/renderer.h"
    "render/vertex.h"
    "shapes/triangle.h"
    "app.cpp"
    "app.h"
    "noncopyable.h"
    "types.h"
)

target_sources(${TARGET_NAME} PRIVATE ${srcs})