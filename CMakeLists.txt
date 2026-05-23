cmake_minimum_required(VERSION 3.20)

project(DX12GameEngine LANGUAGES CXX)

add_executable(DX12GameEngine WIN32
    src/main.cpp
    src/core/Application.cpp
    src/platform/Win32Window.cpp
    src/renderer/DX12Renderer.cpp
)

target_include_directories(DX12GameEngine PRIVATE src)

target_compile_features(DX12GameEngine PRIVATE cxx_std_20)

target_compile_definitions(DX12GameEngine PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
)

target_link_libraries(DX12GameEngine PRIVATE
    d3d12
    dxgi
    dxguid
)

if(MSVC)
    target_compile_options(DX12GameEngine PRIVATE /W4 /permissive-)
endif()

