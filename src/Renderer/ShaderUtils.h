#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

namespace d3d12::utils
{

// Loads compiled shader bytecode from disk.
[[nodiscard]] std::vector<std::byte> LoadShaderBytecode(
    const std::filesystem::path& path
);

} // namespace d3d12::utils
