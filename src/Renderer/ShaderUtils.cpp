#include "Renderer/ShaderUtils.h"

#include <fstream>
#include <stdexcept>

namespace d3d12::utils
{

std::vector<std::byte> LoadShaderBytecode(
    const std::filesystem::path& path
)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file)
    {
        throw std::runtime_error(
            "Failed to open shader: " + path.string()
        );
    }

    const std::streamsize fileSize =
        static_cast<std::streamsize>(file.tellg());

    if (fileSize <= 0)
    {
        throw std::runtime_error(
            "Shader file is empty: " + path.string()
        );
    }

    const auto byteCount = static_cast<std::size_t>(fileSize);
    std::vector<std::byte> bytecode(byteCount);

    file.seekg(0, std::ios::beg);

    if (!file.read(
        reinterpret_cast<char*>(bytecode.data()),
        static_cast<std::streamsize>(bytecode.size())
    ))
    {
        throw std::runtime_error(
            "Failed to read shader: " + path.string()
        );
    }

    return bytecode;
}

} // namespace d3d12::utils
