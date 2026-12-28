cmake_minimum_required(VERSION 4.0)
project(nvim-glsl-core CXX)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_SHARED_LIBS OFF)

find_package(Threads REQUIRED)

# Disable options we don't need for glslang
foreach(option BUILD_EXTERNAL ENABLE_PCH ENABLE_SPIRV ENABLE_OPT ENABLE_HLSL ENABLE_GLSLANG_BINARIES GLSLANG_TESTS GLSLANG_ENABLE_INSTALL)
  set(${option} OFF CACHE BOOL "" FORCE)
endforeach()

include(FetchContent)
FetchContent_Declare(glslang
  URL https://github.com/KhronosGroup/glslang/archive/refs/tags/16.7.0.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP OFF)
FetchContent_MakeAvailable(glslang)
target_compile_options(glslang PRIVATE -w) # Warnings are no fun :(

add_executable(nvim-glsl-core
    src/main.cpp
    src/BinaryStream.cpp
    src/Config.cpp
    src/ShaderCompiler.cpp

    include/BinaryStream.hpp
    include/Config.hpp
    include/ShaderCompiler.hpp
)
target_include_directories(nvim-glsl-core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(nvim-glsl-core PRIVATE glslang glslang-default-resource-limits Threads::Threads)
target_compile_options(nvim-glsl-core PRIVATE -Wall -Wextra)

