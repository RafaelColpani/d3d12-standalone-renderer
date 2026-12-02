#pragma once

#include <Windows.h>

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace d3d12::utils
{

// Converts failed HRESULT values into exceptions with a readable error code.
inline void ThrowIfFailed(HRESULT result, std::string_view operation)
{
    if (SUCCEEDED(result))
    {
        return;
    }

    std::ostringstream message;
    message << operation
            << " failed. HRESULT = 0x"
            << std::hex << std::uppercase
            << static_cast<unsigned long>(result);

    throw std::runtime_error(message.str());
}

} // namespace d3d12::utils
