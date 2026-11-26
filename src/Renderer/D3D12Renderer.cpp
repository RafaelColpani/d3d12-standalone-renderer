#include "D3D12Renderer.h"
#include <d3d12sdklayers.h>

#include <sstream>
#include <iomanip>
#include <stdexcept>

//Error handling
void D3D12Renderer::CheckHR(
    HRESULT result,
    const char* operation
){
    if(FAILED(result))
    {
        std::ostringstream message;

        message
            << operation
            << " failed. HRESULT = 0x"
            << std::hex
            << std::uppercase
            << static_cast<unsigned long>(result);

        throw std::runtime_error(message.str());
    }
}

//Creation of a Direct3D 12 device

void D3D12Renderer::Initialize(
    HWND hwnd,
    UINT width,
    UINT height
){
    
}