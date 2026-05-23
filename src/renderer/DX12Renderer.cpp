#include "renderer/DX12Renderer.h"

#include "core/ThrowIfFailed.h"

#include <cmath>
#include <stdexcept>

namespace dx12ge
{
    DX12Renderer::~DX12Renderer()
    {
        if (m_commandQueue && m_fence)
        {
            WaitForGpu();
        }

        if (m_fenceEvent != nullptr)
        {
            CloseHandle(m_fenceEvent);
            m_fenceEvent = nullptr;
        }
    }

    void DX12Renderer::Initialize(HWND hwnd, std::uint32_t width, std::uint32_t height)
    {
        m_hwnd = hwnd;
        m_width = width;
        m_height = height;

        EnableDebugLayer();
        CreateFactory();
        CreateDevice();
        CreateCommandObjects();
        CreateSwapChain();
        CreateRenderTargets();
        CreateFence();
    }

    void DX12Renderer::Resize(std::uint32_t width, std::uint32_t height)
    {
        if (width == 0 || height == 0 || !m_swapChain)
        {
            return;
        }

        WaitForGpu();

        for (auto& renderTarget : m_renderTargets)
        {
            renderTarget.Reset();
        }

        m_width = width;
        m_height = height;

        ThrowIfFailed(m_swapChain->ResizeBuffers(
            FrameCount,
            m_width,
            m_height,
            DXGI_FORMAT_R8G8B8A8_UNORM,
            0));

        m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
        CreateRenderTargets();
    }

    void DX12Renderer::Render(float timeSeconds)
    {
        ThrowIfFailed(m_commandAllocator->Reset());
        ThrowIfFailed(m_commandList->Reset(m_commandAllocator.Get(), nullptr));

        const D3D12_RESOURCE_BARRIER presentToRender = {
            D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
            D3D12_RESOURCE_BARRIER_FLAG_NONE,
            {
                {
                    m_renderTargets[m_frameIndex].Get(),
                    D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                    D3D12_RESOURCE_STATE_PRESENT,
                    D3D12_RESOURCE_STATE_RENDER_TARGET,
                },
            },
        };
        m_commandList->ResourceBarrier(1, &presentToRender);

        const auto rtvHandle = CurrentRenderTargetView();
        const float pulse = (std::sin(timeSeconds * 1.4f) + 1.0f) * 0.5f;
        const float clearColor[] = {
            0.05f + (0.10f * pulse),
            0.08f,
            0.13f + (0.20f * (1.0f - pulse)),
            1.0f,
        };

        m_commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);
        m_commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

        const D3D12_RESOURCE_BARRIER renderToPresent = {
            D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
            D3D12_RESOURCE_BARRIER_FLAG_NONE,
            {
                {
                    m_renderTargets[m_frameIndex].Get(),
                    D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                    D3D12_RESOURCE_STATE_RENDER_TARGET,
                    D3D12_RESOURCE_STATE_PRESENT,
                },
            },
        };
        m_commandList->ResourceBarrier(1, &renderToPresent);

        ThrowIfFailed(m_commandList->Close());

        ID3D12CommandList* commandLists[] = { m_commandList.Get() };
        m_commandQueue->ExecuteCommandLists(1, commandLists);

        ThrowIfFailed(m_swapChain->Present(1, 0));
        WaitForGpu();
        m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
    }

    void DX12Renderer::EnableDebugLayer()
    {
#if defined(_DEBUG)
        Microsoft::WRL::ComPtr<ID3D12Debug> debugController;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
        {
            debugController->EnableDebugLayer();
            m_factoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
        }
#endif
    }

    void DX12Renderer::CreateFactory()
    {
        ThrowIfFailed(CreateDXGIFactory2(m_factoryFlags, IID_PPV_ARGS(&m_factory)));
    }

    void DX12Renderer::CreateDevice()
    {
        Microsoft::WRL::ComPtr<IDXGIAdapter1> chosenAdapter;

        for (UINT adapterIndex = 0;
             m_factory->EnumAdapterByGpuPreference(
                 adapterIndex,
                 DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                 IID_PPV_ARGS(&chosenAdapter)) != DXGI_ERROR_NOT_FOUND;
             ++adapterIndex)
        {
            DXGI_ADAPTER_DESC1 adapterDesc = {};
            chosenAdapter->GetDesc1(&adapterDesc);

            if ((adapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0)
            {
                continue;
            }

            if (SUCCEEDED(D3D12CreateDevice(
                    chosenAdapter.Get(),
                    D3D_FEATURE_LEVEL_11_0,
                    IID_PPV_ARGS(&m_device))))
            {
                return;
            }
        }

        Microsoft::WRL::ComPtr<IDXGIAdapter> warpAdapter;
        ThrowIfFailed(m_factory->EnumWarpAdapter(IID_PPV_ARGS(&warpAdapter)));
        ThrowIfFailed(D3D12CreateDevice(
            warpAdapter.Get(),
            D3D_FEATURE_LEVEL_11_0,
            IID_PPV_ARGS(&m_device)));
    }

    void DX12Renderer::CreateCommandObjects()
    {
        D3D12_COMMAND_QUEUE_DESC queueDesc = {};
        queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

        ThrowIfFailed(m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_commandQueue)));
        ThrowIfFailed(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_commandAllocator)));
        ThrowIfFailed(m_device->CreateCommandList(
            0,
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            m_commandAllocator.Get(),
            nullptr,
            IID_PPV_ARGS(&m_commandList)));
        ThrowIfFailed(m_commandList->Close());
    }

    void DX12Renderer::CreateSwapChain()
    {
        DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
        swapChainDesc.BufferCount = FrameCount;
        swapChainDesc.Width = m_width;
        swapChainDesc.Height = m_height;
        swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        swapChainDesc.SampleDesc.Count = 1;

        Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;
        ThrowIfFailed(m_factory->CreateSwapChainForHwnd(
            m_commandQueue.Get(),
            m_hwnd,
            &swapChainDesc,
            nullptr,
            nullptr,
            &swapChain));

        ThrowIfFailed(m_factory->MakeWindowAssociation(m_hwnd, DXGI_MWA_NO_ALT_ENTER));
        ThrowIfFailed(swapChain.As(&m_swapChain));

        m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
    }

    void DX12Renderer::CreateRenderTargets()
    {
        if (!m_rtvHeap)
        {
            D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
            heapDesc.NumDescriptors = FrameCount;
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
            heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

            ThrowIfFailed(m_device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_rtvHeap)));
            m_rtvDescriptorSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        }

        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();

        for (UINT frame = 0; frame < FrameCount; ++frame)
        {
            ThrowIfFailed(m_swapChain->GetBuffer(frame, IID_PPV_ARGS(&m_renderTargets[frame])));
            m_device->CreateRenderTargetView(m_renderTargets[frame].Get(), nullptr, rtvHandle);
            rtvHandle.ptr += m_rtvDescriptorSize;
        }
    }

    void DX12Renderer::CreateFence()
    {
        ThrowIfFailed(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)));

        m_fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (m_fenceEvent == nullptr)
        {
            throw std::runtime_error("Failed to create D3D12 fence event.");
        }
    }

    void DX12Renderer::WaitForGpu()
    {
        const UINT64 fenceToWaitFor = m_fenceValue;
        ThrowIfFailed(m_commandQueue->Signal(m_fence.Get(), fenceToWaitFor));
        ++m_fenceValue;

        if (m_fence->GetCompletedValue() < fenceToWaitFor)
        {
            ThrowIfFailed(m_fence->SetEventOnCompletion(fenceToWaitFor, m_fenceEvent));
            WaitForSingleObject(m_fenceEvent, INFINITE);
        }
    }

    D3D12_CPU_DESCRIPTOR_HANDLE DX12Renderer::CurrentRenderTargetView() const
    {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
        handle.ptr += static_cast<SIZE_T>(m_frameIndex) * static_cast<SIZE_T>(m_rtvDescriptorSize);
        return handle;
    }
}

