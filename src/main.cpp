#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>

#include <iostream>
#include <iomanip>

int main()
{
    //Interface that represents the graphics device used by the application
    //Windows Runtime Library (WRL) - lifetime of COM interfaces.
    Microsoft::WRL::ComPtr<ID3D12Device> device;

    //Init Direct3D 12 device
    const HRESULT result = D3D12CreateDevice(
        nullptr,
        D3D_FEATURE_LEVEL_11_0,
        IID_PPV_ARGS(&device)
    ); 

    if(FAILED(result))
    {
        std::cerr
            << "Failed to initialize Direct3D 12."
            << " HRESULT: 0x"
            << std::hex
            << static_cast<unsigned long>(result)
            << '\n';
        return 1;
    }

    std::cout   
        << "Direct3D 12 device initialized successfully.\n";

    return 0;
}