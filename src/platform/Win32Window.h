#pragma once

#include <Windows.h>

#include <cstdint>
#include <functional>
#include <string>

namespace dx12ge
{
    struct WindowDesc final
    {
        std::wstring title = L"DX12 Game Engine";
        std::uint32_t width = 1280;
        std::uint32_t height = 720;
    };

    class Win32Window final
    {
    public:
        using ResizeCallback = std::function<void(std::uint32_t width, std::uint32_t height)>;

        explicit Win32Window(HINSTANCE instance);
        ~Win32Window();

        Win32Window(const Win32Window&) = delete;
        Win32Window& operator=(const Win32Window&) = delete;

        void Create(const WindowDesc& desc);
        void Show(int commandShow) const;
        bool ProcessMessages();

        void SetResizeCallback(ResizeCallback callback);

        [[nodiscard]] HWND Handle() const;
        [[nodiscard]] std::uint32_t Width() const;
        [[nodiscard]] std::uint32_t Height() const;

    private:
        static LRESULT CALLBACK StaticWindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
        LRESULT WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

        HINSTANCE m_instance = nullptr;
        HWND m_hwnd = nullptr;
        std::uint32_t m_width = 0;
        std::uint32_t m_height = 0;
        bool m_shouldClose = false;
        ResizeCallback m_resizeCallback;
    };
}

