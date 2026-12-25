#include <windows.h>

#include <d3d11.h>
#include <dxgi.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void Check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

using CreateDeviceFn = HRESULT(WINAPI*)(
    IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT,
    const D3D_FEATURE_LEVEL*, UINT, UINT, ID3D11Device**,
    D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);
using CreateDeviceAndSwapChainFn = HRESULT(WINAPI*)(
    IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT,
    const D3D_FEATURE_LEVEL*, UINT, UINT, const DXGI_SWAP_CHAIN_DESC*,
    IDXGISwapChain**, ID3D11Device**, D3D_FEATURE_LEVEL*,
    ID3D11DeviceContext**);
using CoreCreateDeviceFn = HRESULT(WINAPI*)(
    IDXGIFactory*, IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT,
    const D3D_FEATURE_LEVEL*, UINT, UINT, ID3D11Device**, D3D_FEATURE_LEVEL*);

FARPROC FindExport(HMODULE module, const char* name, const char* x86_name) {
    if (FARPROC result = GetProcAddress(module, name)) return result;
    return GetProcAddress(module, x86_name);
}

std::wstring ProxyPath() {
    wchar_t path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return std::wstring();
    std::wstring result(path, length);
    const size_t slash = result.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return std::wstring();
    result.replace(slash + 1, std::wstring::npos, L"d3d11.dll");
    return result;
}

void TestEmu() {
    SetEnvironmentVariableA("DXFIX_MODE", "emu");
    SetEnvironmentVariableA("DXFIX_REQUIRE_FL", "11.0");
    SetEnvironmentVariableA("DXFIX_SPOOF_FL", "true");

    const std::wstring path = ProxyPath();
    Check(!path.empty(), "locate proxy beside test executable");
    if (path.empty()) return;
    HMODULE proxy = LoadLibraryW(path.c_str());
    Check(proxy != nullptr, "load proxy DLL");
    if (proxy == nullptr) return;

    auto create = reinterpret_cast<CreateDeviceFn>(
        FindExport(proxy, "D3D11CreateDevice", "D3D11CreateDevice@40"));
    Check(create != nullptr, "resolve D3D11CreateDevice");
    if (create == nullptr) {
        FreeLibrary(proxy);
        return;
    }
#if defined(_M_IX86) || defined(__i386__)
    Check(GetProcAddress(proxy, "D3D11CreateDevice@40") != nullptr,
          "x86 stdcall alias is exported");
#endif

    const D3D_FEATURE_LEVEL requested[] = {
        D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0
    };
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL obtained = static_cast<D3D_FEATURE_LEVEL>(0);
    const HRESULT hr = create(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                              requested, 2, D3D11_SDK_VERSION, &device,
                              &obtained, &context);
    Check(hr == S_OK, "emu device creation succeeds");
    Check(device != nullptr && context != nullptr, "emu returns device and context");
    Check(obtained == D3D_FEATURE_LEVEL_11_0, "emu reports required level");
    if (device != nullptr && context != nullptr) {
        ID3D11Device* from_context = nullptr;
        ID3D11DeviceContext* from_device = nullptr;
        context->GetDevice(&from_context);
        device->GetImmediateContext(&from_device);
        Check(from_context == device, "emu context preserves device identity");
        Check(from_device != nullptr, "emu device returns context");
        if (from_context != nullptr) from_context->Release();
        if (from_device != nullptr) from_device->Release();
        context->Release();
        device->Release();
    }

    obtained = static_cast<D3D_FEATURE_LEVEL>(0);
    const HRESULT probe_hr = create(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                    requested, 2, D3D11_SDK_VERSION, nullptr,
                                    &obtained, nullptr);
    Check(probe_hr == S_FALSE, "feature-level probe returns S_FALSE");
    Check(obtained == D3D_FEATURE_LEVEL_11_0, "probe reports required level");

    device = reinterpret_cast<ID3D11Device*>(static_cast<uintptr_t>(1));
    context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(1));
    obtained = D3D_FEATURE_LEVEL_11_0;
    const HRESULT invalid_hr = create(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, requested, 2, 0,
        &device, &obtained, &context);
    Check(invalid_hr == E_INVALIDARG && device == nullptr && context == nullptr &&
              obtained == static_cast<D3D_FEATURE_LEVEL>(0),
          "invalid creation arguments clear all outputs");

    auto create_swapchain = reinterpret_cast<CreateDeviceAndSwapChainFn>(
        FindExport(proxy, "D3D11CreateDeviceAndSwapChain",
                   "D3D11CreateDeviceAndSwapChain@48"));
    Check(create_swapchain != nullptr, "resolve D3D11CreateDeviceAndSwapChain");
    if (create_swapchain != nullptr) {
        device = nullptr;
        context = nullptr;
        obtained = static_cast<D3D_FEATURE_LEVEL>(0);
        const HRESULT swap_hr = create_swapchain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, requested, 2,
            D3D11_SDK_VERSION, nullptr, nullptr, &device, &obtained, &context);
        Check(swap_hr == S_OK && device != nullptr && context != nullptr,
              "device-only swap-chain entry supports emu fallback");
        if (device != nullptr) device->Release();
        if (context != nullptr) context->Release();
    }

    auto core_create = reinterpret_cast<CoreCreateDeviceFn>(
        FindExport(proxy, "D3D11CoreCreateDevice", "D3D11CoreCreateDevice@40"));
    Check(core_create != nullptr, "resolve D3D11CoreCreateDevice");
    if (core_create != nullptr) {
        device = nullptr;
        obtained = static_cast<D3D_FEATURE_LEVEL>(0);
        const HRESULT core_hr = core_create(
            nullptr, nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
            requested, 2, D3D11_SDK_VERSION, &device, &obtained);
        Check(SUCCEEDED(core_hr) && device != nullptr,
              "core creation uses the stub fallback");
        Check(obtained == D3D_FEATURE_LEVEL_11_0,
              "core creation reports required level");
        if (device != nullptr) device->Release();
    }

    FreeLibrary(proxy);
}

void TestRealWrapper() {
    SetEnvironmentVariableA("DXFIX_MODE", "proxy");
    SetEnvironmentVariableA("DXFIX_REQUIRE_FL", "12.0");
    SetEnvironmentVariableA("DXFIX_SPOOF_FL", "true");

    const std::wstring path = ProxyPath();
    Check(!path.empty(), "locate proxy beside real-wrapper test");
    if (path.empty()) return;
    HMODULE proxy = LoadLibraryW(path.c_str());
    Check(proxy != nullptr, "load proxy for real-wrapper test");
    if (proxy == nullptr) return;

    auto create = reinterpret_cast<CreateDeviceFn>(
        FindExport(proxy, "D3D11CreateDevice", "D3D11CreateDevice@40"));
    Check(create != nullptr, "resolve real-wrapper create function");
    if (create == nullptr) {
        FreeLibrary(proxy);
        return;
    }

    const D3D_FEATURE_LEVEL requested[] = {D3D_FEATURE_LEVEL_11_0};
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL obtained = static_cast<D3D_FEATURE_LEVEL>(0);
    const HRESULT hr = create(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
                              requested, 1, D3D11_SDK_VERSION, &device,
                              &obtained, &context);
    if (FAILED(hr)) {
        std::cerr << "WARP device creation failed: 0x" << std::hex
                  << static_cast<unsigned long>(hr) << '\n';
        Check(false, "WARP device creation for wrapper test");
        FreeLibrary(proxy);
        return;
    }

    Check(device != nullptr && context != nullptr, "real wrapper outputs are non-null");
    Check(obtained == D3D_FEATURE_LEVEL_12_0, "spoofed obtained level");
    if (device != nullptr && context != nullptr) {
        Check(device->GetFeatureLevel() == D3D_FEATURE_LEVEL_12_0,
              "wrapped device reports spoofed level");
        ID3D11Device* from_context = nullptr;
        context->GetDevice(&from_context);
        Check(from_context == device, "real context preserves device wrapper");

        ID3D11DeviceContext* second_context = nullptr;
        device->GetImmediateContext(&second_context);
        Check(second_context != nullptr, "wrapped device creates context wrapper");
        if (second_context != nullptr) {
            ID3D11Device* second_device = nullptr;
            second_context->GetDevice(&second_device);
            Check(second_device == device, "second context preserves device wrapper");
            if (second_device != nullptr) second_device->Release();
            second_context->Release();
        }
        if (from_context != nullptr) from_context->Release();
        context->Release();
        device->Release();
    }

    // Exercise the context-only form separately.  FinishDeviceCreation must
    // obtain the device through GetDevice() and keep the wrapper chain alive
    // even though no device output was requested.
    device = nullptr;
    context = nullptr;
    obtained = static_cast<D3D_FEATURE_LEVEL>(0);
    const HRESULT context_only_hr = create(
        nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, requested, 1,
        D3D11_SDK_VERSION, nullptr, &obtained, &context);
    Check(SUCCEEDED(context_only_hr) && context != nullptr,
          "real context-only creation succeeds");
    Check(obtained == D3D_FEATURE_LEVEL_12_0,
          "context-only creation reports spoofed level");
    if (context != nullptr) {
        ID3D11Device* from_context = nullptr;
        context->GetDevice(&from_context);
        Check(from_context != nullptr &&
                  from_context->GetFeatureLevel() == D3D_FEATURE_LEVEL_12_0,
              "context-only creation preserves wrapped device");
        if (from_context != nullptr) from_context->Release();
        context->Release();
    }

    device = nullptr;
    obtained = static_cast<D3D_FEATURE_LEVEL>(0);
    const HRESULT device_only_hr = create(
        nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, requested, 1,
        D3D11_SDK_VERSION, &device, &obtained, nullptr);
    Check(SUCCEEDED(device_only_hr) && device != nullptr,
          "real device-only creation succeeds");
    if (device != nullptr) {
        Check(device->GetFeatureLevel() == D3D_FEATURE_LEVEL_12_0,
              "device-only creation preserves spoofed device");
        device->Release();
    }

    FreeLibrary(proxy);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: test_proxy.exe --emu|--real\n";
        return 2;
    }
    const std::string mode = argv[1];
    if (mode == "--emu") TestEmu();
    else if (mode == "--real") TestRealWrapper();
    else return 2;

    if (failures != 0) {
        std::cerr << failures << " proxy test(s) failed\n";
        return 1;
    }
    std::cout << "All proxy tests passed (" << mode << ")\n";
    return 0;
}
