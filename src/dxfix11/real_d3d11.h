// Loader for the *genuine* system d3d11.dll.
//
// Our module is also called d3d11.dll.  Never use GetModuleHandle(L"d3d11.dll")
// or a plain LoadLibrary(L"d3d11.dll"): that can resolve to this proxy and
// recurse.  An absolute path in the process's system directory is required.
#pragma once

#include <windows.h>

#include <d3d11.h>
#include <dxgi.h>

#include <string>

namespace dxfix {

using PFN_D3D11CreateDevice = HRESULT(WINAPI*)(
    IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL*,
    UINT, UINT, ID3D11Device**, D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);

using PFN_D3D11CreateDeviceAndSwapChain = HRESULT(WINAPI*)(
    IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL*,
    UINT, UINT, const DXGI_SWAP_CHAIN_DESC*, IDXGISwapChain**, ID3D11Device**,
    D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);

// These entry points are not part of the public application API.  Their
// Windows 10 ABI is nevertheless fixed; do not replace them with a generic
// pointer forwarder.  In particular, the x86 stdcall stack cleanup depends on
// the exact number of arguments.
using PFN_D3D11CoreCreateDevice = HRESULT(WINAPI*)(
    IDXGIFactory*, IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT,
    const D3D_FEATURE_LEVEL*, UINT, UINT, ID3D11Device**, D3D_FEATURE_LEVEL*);
using PFN_D3D11CoreCreateLayeredDevice = HRESULT(WINAPI*)(
    const void*, DWORD, const void*, REFIID, void**);
using PFN_D3D11CoreGetLayeredDeviceSize = SIZE_T(WINAPI*)(const void*, DWORD);
using PFN_D3D11CoreRegisterLayers = HRESULT(WINAPI*)(const void*, DWORD);
using PFN_D3D11On12CreateDevice = HRESULT(WINAPI*)(
    IUnknown*, UINT, const D3D_FEATURE_LEVEL*, UINT, IUnknown* const*, UINT,
    UINT, ID3D11Device**, ID3D11DeviceContext**, D3D_FEATURE_LEVEL*);
using PFN_OpenAdapter10 = HRESULT(WINAPI*)(void*);

// Windows x86 import libraries commonly use the stdcall-decorated export
// names.  Prefer the canonical name, then try the @N spelling used by the
// system runtime.  The extra lookup is harmless on x64.
inline FARPROC ResolveExport(HMODULE module, const char* name,
                             const char* x86_name) {
    if (FARPROC result = GetProcAddress(module, name)) return result;
    return GetProcAddress(module, x86_name);
}

struct RealD3D11 {
    HMODULE mod = nullptr;

    PFN_D3D11CreateDevice CreateDevice = nullptr;
    PFN_D3D11CreateDeviceAndSwapChain CreateDeviceAndSwapChain = nullptr;
    PFN_D3D11CoreCreateDevice CoreCreateDevice = nullptr;
    PFN_D3D11CoreCreateLayeredDevice CoreCreateLayeredDevice = nullptr;
    PFN_D3D11CoreGetLayeredDeviceSize CoreGetLayeredDeviceSize = nullptr;
    PFN_D3D11CoreRegisterLayers CoreRegisterLayers = nullptr;
    PFN_D3D11On12CreateDevice On12CreateDevice = nullptr;
    PFN_OpenAdapter10 OpenAdapter10 = nullptr;
    PFN_OpenAdapter10 OpenAdapter10_2 = nullptr;

    bool Loaded() const { return mod != nullptr; }

    // Load %WINDIR%\System32\d3d11.dll (SysWOW64 for a 32-bit process) and
    // resolve the exports used by the proxy.  No d3d11.lib import is needed.
    bool Load(HMODULE self = nullptr) {
        if (mod != nullptr) return true;

        wchar_t dir[MAX_PATH] = {};
        const UINT n = GetSystemDirectoryW(dir, MAX_PATH);
        if (n == 0 || n >= MAX_PATH) return false;
        const std::wstring path = std::wstring(dir) + L"\\d3d11.dll";

        // Do not let a manually installed copy in System32/SysWOW64 resolve to
        // itself.  The handle check also covers 8.3/short-path aliases.
        if (self != nullptr) {
            wchar_t self_path[MAX_PATH] = {};
            const DWORD self_length = GetModuleFileNameW(self, self_path, MAX_PATH);
            if (self_length != 0 && self_length < MAX_PATH &&
                _wcsicmp(self_path, path.c_str()) == 0) {
                return false;
            }
        }

        HMODULE m = LoadLibraryW(path.c_str());
        if (m == nullptr) return false;
        if (m == self) {
            FreeLibrary(m);
            return false;
        }
        mod = m;

        CreateDevice = reinterpret_cast<PFN_D3D11CreateDevice>(
            ResolveExport(m, "D3D11CreateDevice", "D3D11CreateDevice@40"));
        CreateDeviceAndSwapChain = reinterpret_cast<PFN_D3D11CreateDeviceAndSwapChain>(
            ResolveExport(m, "D3D11CreateDeviceAndSwapChain", "D3D11CreateDeviceAndSwapChain@48"));
        CoreCreateDevice = reinterpret_cast<PFN_D3D11CoreCreateDevice>(
            ResolveExport(m, "D3D11CoreCreateDevice", "D3D11CoreCreateDevice@40"));
        CoreCreateLayeredDevice = reinterpret_cast<PFN_D3D11CoreCreateLayeredDevice>(
            ResolveExport(m, "D3D11CoreCreateLayeredDevice", "D3D11CoreCreateLayeredDevice@20"));
        CoreGetLayeredDeviceSize = reinterpret_cast<PFN_D3D11CoreGetLayeredDeviceSize>(
            ResolveExport(m, "D3D11CoreGetLayeredDeviceSize", "D3D11CoreGetLayeredDeviceSize@8"));
        CoreRegisterLayers = reinterpret_cast<PFN_D3D11CoreRegisterLayers>(
            ResolveExport(m, "D3D11CoreRegisterLayers", "D3D11CoreRegisterLayers@8"));
        On12CreateDevice = reinterpret_cast<PFN_D3D11On12CreateDevice>(
            ResolveExport(m, "D3D11On12CreateDevice", "D3D11On12CreateDevice@40"));
        OpenAdapter10 = reinterpret_cast<PFN_OpenAdapter10>(
            ResolveExport(m, "OpenAdapter10", "OpenAdapter10@4"));
        OpenAdapter10_2 = reinterpret_cast<PFN_OpenAdapter10>(
            ResolveExport(m, "OpenAdapter10_2", "OpenAdapter10_2@4"));
        if (CreateDevice == nullptr && CreateDeviceAndSwapChain == nullptr) {
            FreeLibrary(m);
            mod = nullptr;
            return false;
        }
        return true;
    }
};

}  // namespace dxfix
