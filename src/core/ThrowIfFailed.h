#pragma once

#include <Windows.h>

#include <sstream>
#include <stdexcept>

namespace dx12ge
{
    inline void ThrowIfFailed(HRESULT result)
    {
        if (FAILED(result))
        {
            std::ostringstream stream;
            stream << "HRESULT failed: 0x" << std::hex << static_cast<unsigned long>(result);
            throw std::runtime_error(stream.str());
        }
    }
}

