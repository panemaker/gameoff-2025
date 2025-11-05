cmake_minimum_required (VERSION 3.21)

project (GAMEOFF LANGUAGES CXX)

if (MSVC)
    #set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")
    add_executable (gameoff "src/main.cpp")
else()
    add_executable (gameoff "src/main.cpp")
endif()

set(TARGET_NAME gameoff)

add_subdirectory(thirdparty EXCLUDE_FROM_ALL)
add_subdirectory(src)

set(PRECOMPILE_HEADER_FILES 
  <algorithm>
  <array>
  <memory>
  <string>
  <vector>
  <utility>
  <unordered_map>
)

target_precompile_headers(gameoff PRIVATE ${PRECOMPILE_HEADER_FILES})
target_compile_definitions(gameoff PRIVATE "$<$<CONFIG:Debug>:GO_DEBUG=1>" "$<$<CONFIG:Release>:GO_DEBUG=0>")

set_property(TARGET gameoff PROPERTY CXX_STANDARD 26)

# lots of warnings and all warnings as errors
if (MSVC)
    target_compile_options(gameoff PRIVATE /W4 /std:c++latest /INCREMENTAL /ZI /GR- /EHs-c- /D_HAS_EXCEPTIONS=0 /wd4668)
    string(REPLACE "/Zi" "/ZI" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REPLACE "/Zi" "/ZI" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    string(REPLACE "/Zi" "/ZI" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/Zi" "/ZI" CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS_RELWITHDEBINFO}")
    string(REPLACE "/Zi" "/ZI" CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
    string(REPLACE "/EHsc" "/EHs-c-" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REPLACE "/EHsc" "/EHs-c-" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    string(REPLACE "/EHsc" "/EHs-c-" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/EHsc" "/EHs-c-" CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS_RELWITHDEBINFO}")
    string(REPLACE "/EHsc" "/EHs-c-" CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
else()
    target_compile_options(gameoff PRIVATE -Wall -Wextra -pedantic -Werror -fno-rtti -fno-exceptions -Wundef)
endif()

# This allows to include files relative to the root of the src directory with a <> pair
target_include_directories(gameoff PRIVATE ${CMAKE_SOURCE_DIR}/src SYSTEM)

target_link_libraries(gameoff PRIVATE imgui)
target_link_libraries(gameoff PRIVATE SDL3::SDL3)

set(SOURCE_DIR ${CMAKE_SOURCE_DIR}/src/shaders)
set(COMPILED_DIR ${CMAKE_BINARY_DIR}/shaders)

file(GLOB SHADERS ${SOURCE_DIR}/*.hlsl)

foreach(SHADER ${SHADERS})
    get_filename_component(NAME ${SHADER} NAME_WLE)
    set(OUTPUT_SPV ${COMPILED_DIR}/SPIRV/${NAME}.spv)
    set(OUTPUT_MSL ${COMPILED_DIR}/MSL/${NAME}.msl)
    set(OUTPUT_DXIL ${COMPILED_DIR}/DXIL/${NAME}.dxil)

    add_custom_command(
        OUTPUT ${OUTPUT_SPV}
        COMMAND shadercross "${SHADER}" -o "${OUTPUT_SPV}"
        DEPENDS ${SHADER}
        COMMENT "Cross-compiling ${NAME}.hlsl"
        VERBATIM
    )
    add_custom_command(
        OUTPUT ${OUTPUT_MSL}
        COMMAND shadercross "${SHADER}" -o "${OUTPUT_MSL}"
        DEPENDS ${SHADER}
        COMMENT "Cross-compiling ${NAME}.hlsl"
        VERBATIM
    )
    add_custom_command(
        OUTPUT ${OUTPUT_DXIL}
        COMMAND shadercross ${SHADER} -o ${OUTPUT_DXIL}
        DEPENDS ${SHADER}
        COMMENT "Cross-compiling ${NAME}.hlsl"
        VERBATIM
    )

    list(APPEND COMPILED_SHADERS ${OUTPUT_SPV} ${OUTPUT_MSL} ${OUTPUT_DXIL})
endforeach()

# Create a target that builds all shaders
add_custom_target(build_shaders ALL DEPENDS ${COMPILED_SHADERS})

if (WIN32)
    add_dependencies(gameoff copy_dxc_dlls)
endif()
add_dependencies(gameoff build_shaders)
