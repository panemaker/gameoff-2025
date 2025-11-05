set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_VENDORED ON CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_SPIRVCROSS_SHARED OFF CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_DXC ON CACHE BOOL "" FORCE)
set(ENABLE_SPIRV_CODEGEN ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)

add_subdirectory(sdl)
add_subdirectory(shadercross)

if (WIN32)
    add_dependencies(gameoff copy_dxc_dlls)

    set(SHADERCROSS_DIR "${CMAKE_BINARY_DIR}/thirdparty/shadercross/")
    set(DXC_DLL_DIR      "${CMAKE_BINARY_DIR}/thirdparty/shadercross/external/DirectXShaderCompiler/bin/")

    add_custom_target(copy_dxc_dlls ALL
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${DXC_DLL_DIR}/dxcompiler.dll" "${SHADERCROSS_DIR}/dxcompiler.dll"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${DXC_DLL_DIR}/dxil.dll" "${SHADERCROSS_DIR}/dxil.dll"
    )
    add_dependencies(copy_dxc_dlls shadercross)
endif()

if (NOT TARGET imgui)
    include(imgui.cmake)
endif()