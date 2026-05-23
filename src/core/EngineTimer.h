#pragma once

#include <chrono>

namespace dx12ge
{
    class EngineTimer final
    {
    public:
        void Reset()
        {
            m_start = Clock::now();
            m_previous = m_start;
            m_deltaSeconds = 0.0f;
        }

        void Tick()
        {
            const auto now = Clock::now();
            m_deltaSeconds = std::chrono::duration<float>(now - m_previous).count();
            m_previous = now;
        }

        [[nodiscard]] float DeltaSeconds() const
        {
            return m_deltaSeconds;
        }

        [[nodiscard]] float TotalSeconds() const
        {
            return std::chrono::duration<float>(Clock::now() - m_start).count();
        }

    private:
        using Clock = std::chrono::steady_clock;

        Clock::time_point m_start = Clock::now();
        Clock::time_point m_previous = m_start;
        float m_deltaSeconds = 0.0f;
    };
}

