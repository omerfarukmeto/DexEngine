#include "platform/Win32Window.h"

#include <stdexcept>
#include <utility>

namespace dx12ge
{
    namespace
    {
        constexpr wchar_t WindowClassName[] = L"DX12GameEngineWindowClass";
    }

    Win32Window::Win32Window(HINSTANCE instance)
        : m_instance(instance)
    {
    }

    Win32Window::~Win32Window()
    {
        if (m_hwnd != nullptr)
        {
            DestroyWindow(m_hwnd);
            m_hwnd = nullptr;
        }

        UnregisterClassW(WindowClassName, m_instance);
    }

    void Win32Window::Create(const WindowDesc& desc)
    {
        WNDCLASSEXW windowClass = {};
        windowClass.cbSize = sizeof(WNDCLASSEXW);
        windowClass.style = CS_HREDRAW | CS_VREDRAW;
        windowClass.lpfnWndProc = &Win32Window::StaticWindowProc;
        windowClass.hInstance = m_instance;
        windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        windowClass.lpszClassName = WindowClassName;

        if (RegisterClassExW(&windowClass) == 0)
        {
            throw std::runtime_error("Failed to register Win32 window class.");
        }

        RECT windowRect = {
            0,
            0,
            static_cast<LONG>(desc.width),
            static_cast<LONG>(desc.height),
        };

        AdjustWindowRect(&windowRect, WS_OVERLAPPEDWINDOW, FALSE);

        m_width = desc.width;
        m_height = desc.height;

        m_hwnd = CreateWindowExW(
            0,
            WindowClassName,
            desc.title.c_str(),
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            windowRect.right - windowRect.left,
            windowRect.bottom - windowRect.top,
            nullptr,
            nullptr,
            m_instance,
            this);

        if (m_hwnd == nullptr)
        {
            throw std::runtime_error("Failed to create Win32 window.");
        }
    }

    void Win32Window::Show(int commandShow) const
    {
        ShowWindow(m_hwnd, commandShow);
    }

    bool Win32Window::ProcessMessages()
    {
        MSG message = {};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT)
            {
                return false;
            }

            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

        return !m_shouldClose;
    }

    void Win32Window::SetResizeCallback(ResizeCallback callback)
    {
        m_resizeCallback = std::move(callback);
    }

    HWND Win32Window::Handle() const
    {
        return m_hwnd;
    }

    std::uint32_t Win32Window::Width() const
    {
        return m_width;
    }

    std::uint32_t Win32Window::Height() const
    {
        return m_height;
    }

    LRESULT CALLBACK Win32Window::StaticWindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        Win32Window* window = nullptr;

        if (message == WM_NCCREATE)
        {
            const auto createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
            window = static_cast<Win32Window*>(createStruct->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
        }
        else
        {
            window = reinterpret_cast<Win32Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        }

        if (window != nullptr)
        {
            return window->WindowProc(hwnd, message, wParam, lParam);
        }

        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    LRESULT Win32Window::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message)
        {
        case WM_CLOSE:
            m_shouldClose = true;
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED)
            {
                const auto width = static_cast<std::uint32_t>(LOWORD(lParam));
                const auto height = static_cast<std::uint32_t>(HIWORD(lParam));

                if (width > 0 && height > 0)
                {
                    m_width = width;
                    m_height = height;

                    if (m_resizeCallback)
                    {
                        m_resizeCallback(width, height);
                    }
                }
            }
            return 0;
        default:
            return DefWindowProcW(hwnd, message, wParam, lParam);
        }
    }
}

