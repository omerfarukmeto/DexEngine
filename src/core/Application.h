#pragma once

#include "core/EngineTimer.h"
#include "platform/Win32Window.h"
#include "renderer/DX12Renderer.h"

#include <Windows.h>

namespace dx12ge
{
    class Application final
    {
    public:
        explicit Application(HINSTANCE instance);

        int Run(int commandShow = SW_SHOW);

    private:
        HINSTANCE m_instance = nullptr;
        Win32Window m_window;
        DX12Renderer m_renderer;
        EngineTimer m_timer;
    };
}

