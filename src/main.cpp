#include "core/Application.h"

#include <Windows.h>

#include <exception>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int commandShow)
{
    try
    {
        dx12ge::Application app(instance);
        return app.Run(commandShow);
    }
    catch (const std::exception& exception)
    {
        MessageBoxA(nullptr, exception.what(), "DX12 Game Engine - Fatal Error", MB_ICONERROR | MB_OK);
        return -1;
    }
}

