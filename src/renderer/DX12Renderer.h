#pragma once

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <array>
#include <cstdint>

namespace dx12ge
{
    class DX12Renderer final
    {
    public:
        DX12Renderer() = default;
        ~DX12Renderer();

        DX12Renderer(const DX12Renderer&) = delete;
        DX12Renderer& operator=(const DX12Renderer&) = delete;

        void Initialize(HWND hwnd, std::uint32_t width, std::uint32_t height);
        void Resize(std::uint32_t width, std::uint32_t height);
        void Render(float timeSeconds);

    private:
        static constexpr UINT FrameCount = 2;

        void EnableDebugLayer();
        void CreateFactory();
        void CreateDevice();
        void CreateCommandObjects();
        void CreateSwapChain();
        void CreateRenderTargets();
        void CreateFence();
        void WaitForGpu();

        [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE CurrentRenderTargetView() const;

        HWND m_hwnd = nullptr;
        std::uint32_t m_width = 0;
        std::uint32_t m_height = 0;
        UINT m_frameIndex = 0;
        UINT m_rtvDescriptorSize = 0;
        UINT m_factoryFlags = 0;
        UINT64 m_fenceValue = 1;
        HANDLE m_fenceEvent = nullptr;

        Microsoft::WRL::ComPtr<IDXGIFactory6> m_factory;
        Microsoft::WRL::ComPtr<ID3D12Device2> m_device;
        Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue;
        Microsoft::WRL::ComPtr<IDXGISwapChain4> m_swapChain;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
        Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_commandAllocator;
        Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;
        Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;
        std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, FrameCount> m_renderTargets;
    };
}

