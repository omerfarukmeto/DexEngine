#include "core/Application.h"

namespace dx12ge
{
    Application::Application(HINSTANCE instance)
        : m_instance(instance)
        , m_window(instance)
    {
    }

    int Application::Run(int commandShow)
    {
        WindowDesc windowDesc = {};
        windowDesc.title = L"DX12 Game Engine";
        windowDesc.width = 1280;
        windowDesc.height = 720;

        m_window.Create(windowDesc);
        m_renderer.Initialize(m_window.Handle(), m_window.Width(), m_window.Height());
        m_window.SetResizeCallback([this](std::uint32_t width, std::uint32_t height) {
            m_renderer.Resize(width, height);
        });

        m_window.Show(commandShow);
        m_timer.Reset();

        while (m_window.ProcessMessages())
        {
            m_timer.Tick();
            m_renderer.Render(m_timer.TotalSeconds());
        }

        return 0;
    }
}

