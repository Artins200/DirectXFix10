// DirectXFix10 compatibility proxy for d3d11.dll.
//
// The DLL is loaded by applications instead of the system d3d11.dll.  It loads
// the genuine DLL by an absolute path from the Windows system directory and
// forwards calls to it.  No d3d11.lib import is used, so there is no accidental
// dependency on the DLL being proxied.
#include <windows.h>

#include <d3d11.h>
#include <dxgi.h>

#include <map>
#include <new>
#include <string>

#include "config.h"
#include "context_wrap.h"
#include "device_wrap.h"
#include "log.h"
#include "real_d3d11.h"
#include "stub_device.h"

namespace {

HMODULE g_module = nullptr;
INIT_ONCE g_once = INIT_ONCE_STATIC_INIT;

dxfix::RealD3D11 g_real;
dxfix::Config g_config;

std::wstring ModuleDirectory() {
    wchar_t path[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameW(g_module, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return L".";
    std::wstring result(path, n);
    const size_t slash = result.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : result.substr(0, slash);
}

std::string Narrow(const std::wstring& value) {
    if (value.empty()) return std::string();
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1,
                                         nullptr, 0, nullptr, nullptr);
    if (size <= 1) return std::string();
    std::string result(static_cast<size_t>(size), '\0');
    const int written = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1,
                                            result.data(), size,
                                            nullptr, nullptr);
    if (written <= 1) return std::string();
    result.resize(static_cast<size_t>(written - 1));
    return result;
}

std::map<std::string, std::string> Environment() {
    std::map<std::string, std::string> result;
    const char* names[] = {"DXFIX_MODE", "DXFIX_SPOOF_FL", "DXFIX_REQUIRE_FL", "DXFIX_LOG"};
    for (const char* name : names) {
        const DWORD needed = GetEnvironmentVariableA(name, nullptr, 0);
        if (needed <= 1) continue;
        std::string value(static_cast<size_t>(needed), '\0');
        const DWORD written = GetEnvironmentVariableA(name, value.data(), needed);
        if (written > 0 && written < needed) {
            value.resize(written);
            result[name] = value;
        }
    }
    return result;
}

BOOL CALLBACK Initialize(PINIT_ONCE, PVOID, PVOID*) {
    const std::wstring ini = ModuleDirectory() + L"\\dxfix11.ini";
    g_config = dxfix::LoadConfig(Narrow(ini), Environment());
    dxfix::LogInit(g_config.log);

    if (g_config.mode == dxfix::Mode::Emu) {
        dxfix::Logf("dxfix11: emulation mode; system d3d11.dll will not be loaded");
        return TRUE;
    }

    if (g_real.Load(g_module)) {
        dxfix::Logf("dxfix11: loaded real d3d11.dll; mode=%s spoof=%s require=%s",
                    dxfix::ModeName(g_config.mode).c_str(),
                    g_config.spoof_feature_level ? "yes" : "no",
                    dxfix::FeatureLevelName(g_config.require_feature_level).c_str());
    } else {
        dxfix::Logf("dxfix11: system d3d11.dll is unavailable; mode=%s",
                    dxfix::ModeName(g_config.mode).c_str());
    }
    return TRUE;
}

void EnsureInitialized() {
    InitOnceExecuteOnce(&g_once, Initialize, nullptr, nullptr);
}

D3D_FEATURE_LEVEL RequestedLevel(const D3D_FEATURE_LEVEL* levels, UINT count) {
    if (levels == nullptr || count == 0) return static_cast<D3D_FEATURE_LEVEL>(0);
    D3D_FEATURE_LEVEL result = static_cast<D3D_FEATURE_LEVEL>(0);
    for (UINT i = 0; i < count; ++i) {
        if (levels[i] > result) result = levels[i];
    }
    return result;
}

D3D_FEATURE_LEVEL ReportLevel(D3D_FEATURE_LEVEL actual,
                              const D3D_FEATURE_LEVEL* levels, UINT count) {
    D3D_FEATURE_LEVEL report = actual;
    if (g_config.require_feature_level != 0 &&
        report < static_cast<D3D_FEATURE_LEVEL>(g_config.require_feature_level)) {
        report = static_cast<D3D_FEATURE_LEVEL>(g_config.require_feature_level);
    }
    if (g_config.spoof_feature_level) {
        const D3D_FEATURE_LEVEL requested = RequestedLevel(levels, count);
        if (requested > report) report = requested;
    }
    return report;
}

void ClearCreationOutputs(ID3D11Device** device, D3D_FEATURE_LEVEL* level,
                          ID3D11DeviceContext** context) {
    if (device != nullptr) *device = nullptr;
    if (level != nullptr) *level = static_cast<D3D_FEATURE_LEVEL>(0);
    if (context != nullptr) *context = nullptr;
}

void ReleaseFailedCreationOutputs(ID3D11Device** device,
                                  ID3D11DeviceContext** context,
                                  IDXGISwapChain** swapchain) {
    // These pointers were produced by the failed real call, unlike the output
    // variables cleared before that call.  Release them before retrying so a
    // runtime that returns partial outputs on failure cannot leak them.
    if (device != nullptr && *device != nullptr) {
        (*device)->Release();
        *device = nullptr;
    }
    if (context != nullptr && *context != nullptr) {
        (*context)->Release();
        *context = nullptr;
    }
    if (swapchain != nullptr && *swapchain != nullptr) {
        (*swapchain)->Release();
        *swapchain = nullptr;
    }
}

HRESULT FailCreation(ID3D11Device** device, D3D_FEATURE_LEVEL* level,
                     ID3D11DeviceContext** context, IDXGISwapChain** swapchain,
                     HRESULT hr) {
    ReleaseFailedCreationOutputs(device, context, swapchain);
    ClearCreationOutputs(device, level, context);
    return hr;
}

HRESULT FinishDeviceCreation(ID3D11Device** device_out,
                             ID3D11DeviceContext** immediate_context,
                             D3D_FEATURE_LEVEL* obtained_level,
                             const D3D_FEATURE_LEVEL* feature_levels,
                             UINT levels, HRESULT hr) {
    // The real API returns owned references.  Keep those references until the
    // output wrappers have been created; every early exit below then has a
    // clearly defined owner.
    ID3D11Device* real_device = nullptr;
    ID3D11DeviceContext* real_context = nullptr;
    bool device_reference_owned = false;

    if (device_out != nullptr && *device_out != nullptr) {
        real_device = *device_out;
        device_reference_owned = true;
    }
    if (immediate_context != nullptr && *immediate_context != nullptr) {
        real_context = *immediate_context;
    }

    // A context-only call still has a device available through GetDevice().
    // Obtain a temporary owned reference so it can be wrapped consistently.
    if (real_device == nullptr && real_context != nullptr) {
        real_context->GetDevice(&real_device);
        device_reference_owned = real_device != nullptr;
    }

    if (real_device == nullptr) {
        // The feature-level-only probe form has no objects to wrap.
        if (obtained_level != nullptr && *obtained_level != 0) {
            *obtained_level = ReportLevel(*obtained_level, feature_levels, levels);
        }
        return hr;
    }

    const D3D_FEATURE_LEVEL actual = real_device->GetFeatureLevel();
    const D3D_FEATURE_LEVEL report = ReportLevel(actual, feature_levels, levels);

    if (report == actual) {
        if (device_out != nullptr) {
            *device_out = real_device;
        } else if (device_reference_owned) {
            // GetDevice() returned a temporary reference which was not requested.
            real_device->Release();
        }
        if (obtained_level != nullptr) *obtained_level = actual;
        return hr;
    }

    auto* device_wrapper = new (std::nothrow) dxfix::DeviceWrapper(real_device, report);
    if (device_wrapper == nullptr) {
        dxfix::Logf("dxfix11: could not allocate device wrapper");
        if (device_out != nullptr) {
            *device_out = real_device;
        } else if (device_reference_owned) {
            real_device->Release();
        }
        if (obtained_level != nullptr) *obtained_level = actual;
        return hr;
    }
    dxfix::Logf("dxfix11: reporting feature level %s (real %s)",
                dxfix::FeatureLevelName(report).c_str(),
                dxfix::FeatureLevelName(actual).c_str());

    if (real_context != nullptr) {
        auto* context_wrapper = new (std::nothrow) dxfix::ContextWrapper(
            real_context, device_wrapper);
        if (context_wrapper == nullptr) {
            // Do not leave a wrapped device beside a raw context: GetDevice()
            // would bypass the spoof.  Fall back to a consistent raw/raw pair.
            dxfix::Logf("dxfix11: could not allocate context wrapper");
            if (device_out != nullptr) {
                real_device->AddRef();
                *device_out = real_device;
            }
            device_wrapper->Release();
            if (obtained_level != nullptr) *obtained_level = actual;
            return hr;
        }

        // The context wrapper owns one device-wrapper reference.  Transfer the
        // initial device-wrapper reference to the requested device output, or
        // drop it for a context-only call.
        *immediate_context = context_wrapper;
        if (device_out != nullptr) {
            *device_out = device_wrapper;
        } else {
            device_wrapper->Release();
        }
        if (obtained_level != nullptr) *obtained_level = report;
        return hr;
    }

    if (device_out != nullptr) {
        *device_out = device_wrapper;
    } else {
        device_wrapper->Release();
    }
    if (obtained_level != nullptr) *obtained_level = report;
    return hr;
}

bool UseStub() {
    return g_config.mode == dxfix::Mode::Emu ||
           (g_config.mode == dxfix::Mode::Auto && !g_real.Loaded());
}

bool ValidCreationArguments(IDXGIAdapter* adapter, D3D_DRIVER_TYPE driver_type,
                            HMODULE software, UINT sdk_version) {
    if (sdk_version != D3D11_SDK_VERSION) return false;

    switch (driver_type) {
        case D3D_DRIVER_TYPE_UNKNOWN:
            if (adapter == nullptr || software != nullptr) return false;
            break;
        case D3D_DRIVER_TYPE_HARDWARE:
        case D3D_DRIVER_TYPE_WARP:
        case D3D_DRIVER_TYPE_REFERENCE:
            if (adapter != nullptr || software != nullptr) return false;
            break;
        case D3D_DRIVER_TYPE_SOFTWARE:
            if (adapter != nullptr || software == nullptr) return false;
            break;
        default:
            return false;
    }
    return true;
}

HRESULT CreateDeviceImpl(IDXGIAdapter* adapter, D3D_DRIVER_TYPE driver_type,
                         HMODULE software, UINT flags,
                         const D3D_FEATURE_LEVEL* feature_levels, UINT levels,
                         UINT sdk_version, ID3D11Device** device_out,
                         D3D_FEATURE_LEVEL* obtained_level,
                         ID3D11DeviceContext** immediate_context) {
    EnsureInitialized();
    ClearCreationOutputs(device_out, obtained_level, immediate_context);

    if (!ValidCreationArguments(adapter, driver_type, software, sdk_version)) {
        return E_INVALIDARG;
    }

    if (UseStub()) {
        D3D_FEATURE_LEVEL level = g_config.require_feature_level != 0
            ? static_cast<D3D_FEATURE_LEVEL>(g_config.require_feature_level)
            : RequestedLevel(feature_levels, levels);
        if (level == static_cast<D3D_FEATURE_LEVEL>(0)) {
            level = D3D_FEATURE_LEVEL_11_0;
        }
        return dxfix::CreateStubDevice(level, flags, device_out, obtained_level,
                                       immediate_context);
    }
    if (!g_real.Loaded() || g_real.CreateDevice == nullptr) return E_FAIL;

    HRESULT hr = g_real.CreateDevice(adapter, driver_type, software, flags,
                                     feature_levels, levels, sdk_version, device_out,
                                     obtained_level, immediate_context);
    if (FAILED(hr)) {
        // Some applications pass an explicit list containing levels unsupported
        // by the current runtime.  Retry with runtime defaults only when the
        // user explicitly requested feature-level compatibility handling.
        if (hr == E_INVALIDARG && feature_levels != nullptr && levels != 0 &&
            ValidCreationArguments(adapter, driver_type, software, sdk_version) &&
            (g_config.spoof_feature_level || g_config.require_feature_level != 0)) {
            ReleaseFailedCreationOutputs(device_out, immediate_context, nullptr);
            ClearCreationOutputs(device_out, obtained_level, immediate_context);
            hr = g_real.CreateDevice(adapter, driver_type, software, flags,
                                     nullptr, 0, sdk_version, device_out,
                                     obtained_level, immediate_context);
        }
        if (FAILED(hr)) {
            return FailCreation(device_out, obtained_level, immediate_context,
                                nullptr, hr);
        }
    }

    return FinishDeviceCreation(device_out, immediate_context, obtained_level,
                                feature_levels, levels, hr);
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
    }
    return TRUE;
}

extern "C" {

HRESULT WINAPI D3D11CreateDevice(
    IDXGIAdapter* adapter, D3D_DRIVER_TYPE driver_type, HMODULE software, UINT flags,
    const D3D_FEATURE_LEVEL* feature_levels, UINT levels, UINT sdk_version,
    ID3D11Device** device_out, D3D_FEATURE_LEVEL* obtained_level,
    ID3D11DeviceContext** immediate_context) {
    return CreateDeviceImpl(adapter, driver_type, software, flags, feature_levels,
                            levels, sdk_version, device_out, obtained_level,
                            immediate_context);
}

HRESULT WINAPI D3D11CreateDeviceAndSwapChain(
    IDXGIAdapter* adapter, D3D_DRIVER_TYPE driver_type, HMODULE software, UINT flags,
    const D3D_FEATURE_LEVEL* feature_levels, UINT levels, UINT sdk_version,
    const DXGI_SWAP_CHAIN_DESC* swapchain_desc, IDXGISwapChain** swapchain,
    ID3D11Device** device_out, D3D_FEATURE_LEVEL* obtained_level,
    ID3D11DeviceContext** immediate_context) {
    EnsureInitialized();
    if (swapchain != nullptr) *swapchain = nullptr;
    ClearCreationOutputs(device_out, obtained_level, immediate_context);

    if (!ValidCreationArguments(adapter, driver_type, software, sdk_version) ||
        (swapchain != nullptr && swapchain_desc == nullptr)) {
        return E_INVALIDARG;
    }

    if (UseStub()) {
        if (swapchain != nullptr) {
            // A detection-only stub cannot create a real DXGI swap chain.  Fail
            // explicitly instead of returning success with a null swap chain.
            return E_NOTIMPL;
        }
        // With no swap-chain output this is the device-only form of the API;
        // provide the same detection/no-op fallback as D3D11CreateDevice.
        D3D_FEATURE_LEVEL level = g_config.require_feature_level != 0
            ? static_cast<D3D_FEATURE_LEVEL>(g_config.require_feature_level)
            : RequestedLevel(feature_levels, levels);
        if (level == static_cast<D3D_FEATURE_LEVEL>(0)) {
            level = D3D_FEATURE_LEVEL_11_0;
        }
        return dxfix::CreateStubDevice(level, flags, device_out, obtained_level,
                                       immediate_context);
    }
    if (!g_real.Loaded() || g_real.CreateDeviceAndSwapChain == nullptr) return E_FAIL;

    HRESULT hr = g_real.CreateDeviceAndSwapChain(
        adapter, driver_type, software, flags, feature_levels, levels, sdk_version,
        swapchain_desc, swapchain, device_out, obtained_level, immediate_context);
    if (FAILED(hr)) {
        if (hr == E_INVALIDARG && feature_levels != nullptr && levels != 0 &&
            ValidCreationArguments(adapter, driver_type, software, sdk_version) &&
            (swapchain == nullptr || swapchain_desc != nullptr) &&
            (g_config.spoof_feature_level || g_config.require_feature_level != 0)) {
            ReleaseFailedCreationOutputs(device_out, immediate_context, swapchain);
            ClearCreationOutputs(device_out, obtained_level, immediate_context);
            hr = g_real.CreateDeviceAndSwapChain(
                adapter, driver_type, software, flags, nullptr, 0, sdk_version,
                swapchain_desc, swapchain, device_out, obtained_level,
                immediate_context);
        }
        if (FAILED(hr)) {
            return FailCreation(device_out, obtained_level, immediate_context,
                                swapchain, hr);
        }
    }

    return FinishDeviceCreation(device_out, immediate_context, obtained_level,
                                feature_levels, levels, hr);
}

// Internal entry points used by some Direct3D runtimes and tools.  These
// signatures match the Windows 10/11 Gallium ABI (D3D11CoreCreateDevice has
// ten arguments and is @40 on x86).  The older six-argument/@24 ABI has an
// incompatible stdcall layout and is intentionally not aliased.  The selected
// .def file publishes canonical names and, on x86, the stdcall aliases.
HRESULT WINAPI D3D11CoreCreateDevice(
    IDXGIFactory* factory, IDXGIAdapter* adapter, D3D_DRIVER_TYPE driver_type,
    HMODULE software, UINT flags, const D3D_FEATURE_LEVEL* feature_levels,
    UINT levels, UINT sdk_version, ID3D11Device** device,
    D3D_FEATURE_LEVEL* obtained_level) {
    EnsureInitialized();
    if (device != nullptr) *device = nullptr;
    if (obtained_level != nullptr) {
        *obtained_level = static_cast<D3D_FEATURE_LEVEL>(0);
    }
    if (!ValidCreationArguments(adapter, driver_type, software, sdk_version)) {
        return E_INVALIDARG;
    }
    if (UseStub()) {
        D3D_FEATURE_LEVEL level = g_config.require_feature_level != 0
            ? static_cast<D3D_FEATURE_LEVEL>(g_config.require_feature_level)
            : RequestedLevel(feature_levels, levels);
        if (level == static_cast<D3D_FEATURE_LEVEL>(0)) {
            level = D3D_FEATURE_LEVEL_11_0;
        }
        return dxfix::CreateStubDevice(level, flags, device, obtained_level, nullptr);
    }
    if (!g_real.Loaded() || g_real.CoreCreateDevice == nullptr) return E_NOTIMPL;
    HRESULT hr = g_real.CoreCreateDevice(
        factory, adapter, driver_type, software, flags, feature_levels, levels,
        sdk_version, device, obtained_level);
    if (FAILED(hr)) {
        if (hr == E_INVALIDARG && feature_levels != nullptr && levels != 0 &&
            ValidCreationArguments(adapter, driver_type, software, sdk_version) &&
            (g_config.spoof_feature_level || g_config.require_feature_level != 0)) {
            ReleaseFailedCreationOutputs(device, nullptr, nullptr);
            if (obtained_level != nullptr) {
                *obtained_level = static_cast<D3D_FEATURE_LEVEL>(0);
            }
            hr = g_real.CoreCreateDevice(
                factory, adapter, driver_type, software, flags, nullptr, 0,
                sdk_version, device, obtained_level);
        }
        if (FAILED(hr)) {
            return FailCreation(device, obtained_level, nullptr, nullptr, hr);
        }
    }
    return FinishDeviceCreation(device, nullptr, obtained_level, feature_levels,
                                levels, hr);
}

HRESULT WINAPI D3D11CoreCreateLayeredDevice(
    const void* unknown0, DWORD unknown1, const void* unknown2,
    REFIID riid, void** object) {
    EnsureInitialized();
    if (object != nullptr) *object = nullptr;
    if (!g_real.Loaded() || g_real.CoreCreateLayeredDevice == nullptr) {
        return E_NOTIMPL;
    }
    const HRESULT hr = g_real.CoreCreateLayeredDevice(
        unknown0, unknown1, unknown2, riid, object);
    if (FAILED(hr) && object != nullptr && *object != nullptr) {
        reinterpret_cast<IUnknown*>(*object)->Release();
        *object = nullptr;
    }
    return hr;
}

SIZE_T WINAPI D3D11CoreGetLayeredDeviceSize(const void* unknown0, DWORD unknown1) {
    EnsureInitialized();
    if (!g_real.Loaded() || g_real.CoreGetLayeredDeviceSize == nullptr) return 0;
    return g_real.CoreGetLayeredDeviceSize(unknown0, unknown1);
}

HRESULT WINAPI D3D11CoreRegisterLayers(const void* unknown0, DWORD unknown1) {
    EnsureInitialized();
    if (!g_real.Loaded() || g_real.CoreRegisterLayers == nullptr) return E_NOTIMPL;
    return g_real.CoreRegisterLayers(unknown0, unknown1);
}

HRESULT WINAPI D3D11On12CreateDevice(
    IUnknown* device, UINT flags, const D3D_FEATURE_LEVEL* feature_levels,
    UINT feature_level_count, IUnknown* const* queues, UINT queue_count,
    UINT node_mask, ID3D11Device** d3d11_device,
    ID3D11DeviceContext** immediate_context,
    D3D_FEATURE_LEVEL* obtained_feature_level) {
    EnsureInitialized();
    if (d3d11_device != nullptr) *d3d11_device = nullptr;
    if (immediate_context != nullptr) *immediate_context = nullptr;
    if (obtained_feature_level != nullptr) {
        *obtained_feature_level = static_cast<D3D_FEATURE_LEVEL>(0);
    }
    if (!g_real.Loaded() || g_real.On12CreateDevice == nullptr) return E_NOTIMPL;
    const HRESULT hr = g_real.On12CreateDevice(
        device, flags, feature_levels, feature_level_count, queues, queue_count,
        node_mask, d3d11_device, immediate_context, obtained_feature_level);
    if (FAILED(hr)) {
        return FailCreation(d3d11_device, obtained_feature_level, immediate_context,
                            nullptr, hr);
    }
    return FinishDeviceCreation(d3d11_device, immediate_context,
                                obtained_feature_level, feature_levels,
                                feature_level_count, hr);
}

HRESULT WINAPI OpenAdapter10(void* adapter) {
    EnsureInitialized();
    if (!g_real.Loaded() || g_real.OpenAdapter10 == nullptr) return E_NOTIMPL;
    return g_real.OpenAdapter10(adapter);
}

HRESULT WINAPI OpenAdapter10_2(void* adapter) {
    EnsureInitialized();
    if (!g_real.Loaded() || g_real.OpenAdapter10_2 == nullptr) return E_NOTIMPL;
    return g_real.OpenAdapter10_2(adapter);
}

}  // extern "C"
