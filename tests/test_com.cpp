#include <windows.h>

#include <d3d11.h>

#include <cstdint>
#include <iostream>

#include "device_wrap.h"
#include "stub_device.h"

namespace {

int failures = 0;

void Check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void TestStubLifetime() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL level = static_cast<D3D_FEATURE_LEVEL>(0);
    Check(dxfix::CreateStubDevice(D3D_FEATURE_LEVEL_10_0, 0, &device, &level,
                                  &context) == S_OK,
          "create stub device and context");
    Check(device != nullptr && context != nullptr, "stub outputs are non-null");
    Check(level == D3D_FEATURE_LEVEL_10_0, "stub obtained level");
    if (device == nullptr || context == nullptr) return;

    ID3D11Device* from_context = nullptr;
    ID3D11DeviceContext* from_device = nullptr;
    context->GetDevice(&from_context);
    device->GetImmediateContext(&from_device);
    Check(from_context == device, "context returns its device");
    Check(from_device == context, "device returns its context");

    device->Release();
    from_context->Release();
    from_device->Release();
    context->Release();
}

void TestStubReleaseOrders() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL level = static_cast<D3D_FEATURE_LEVEL>(0);
    Check(dxfix::CreateStubDevice(D3D_FEATURE_LEVEL_11_0, 0, &device, &level,
                                  &context) == S_OK,
          "create stub for release-order test");
    if (device == nullptr || context == nullptr) return;

    // Releasing the context first must not destroy the device or prevent the
    // device from returning a new context reference later.
    context->Release();
    ID3D11DeviceContext* replacement_context = nullptr;
    device->GetImmediateContext(&replacement_context);
    Check(replacement_context == context,
          "device can return context after original context release");
    if (replacement_context != nullptr) replacement_context->Release();
    device->Release();

    device = nullptr;
    context = nullptr;
    Check(dxfix::CreateStubDevice(D3D_FEATURE_LEVEL_10_1, 0, &device, &level,
                                  &context) == S_OK,
          "create second stub for reverse release-order test");
    if (device == nullptr || context == nullptr) return;

    device->Release();
    ID3D11Device* from_context = nullptr;
    context->GetDevice(&from_context);
    Check(from_context == device,
          "context can return device after original device release");
    if (from_context != nullptr) from_context->Release();
    context->Release();
}

void TestStubOutputArrays() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL level = static_cast<D3D_FEATURE_LEVEL>(0);
    Check(dxfix::CreateStubDevice(D3D_FEATURE_LEVEL_11_0, 0, &device, &level,
                                  &context) == S_OK,
          "create stub for output-array test");
    if (device == nullptr || context == nullptr) return;

    ID3D11Buffer* buffers[2] = {
        reinterpret_cast<ID3D11Buffer*>(static_cast<uintptr_t>(1)),
        reinterpret_cast<ID3D11Buffer*>(static_cast<uintptr_t>(2)),
    };
    context->VSGetConstantBuffers(0, 2, buffers);
    Check(buffers[0] == nullptr && buffers[1] == nullptr,
          "stub clears all constant-buffer outputs");

    UINT strides[2] = {1, 1};
    UINT offsets[2] = {1, 1};
    context->IAGetVertexBuffers(0, 2, buffers, strides, offsets);
    Check(buffers[0] == nullptr && buffers[1] == nullptr &&
              strides[0] == 0 && strides[1] == 0 &&
              offsets[0] == 0 && offsets[1] == 0,
          "stub clears vertex-buffer outputs");

    FLOAT blend[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    context->OMGetBlendState(nullptr, blend, nullptr);
    Check(blend[0] == 0.0f && blend[1] == 0.0f &&
              blend[2] == 0.0f && blend[3] == 0.0f,
          "stub clears blend factor output");

    context->Release();
    device->Release();
}

void TestDeviceOnlyLifetime() {
    ID3D11Device* device = nullptr;
    D3D_FEATURE_LEVEL level = static_cast<D3D_FEATURE_LEVEL>(0);
    Check(dxfix::CreateStubDevice(D3D_FEATURE_LEVEL_11_0, 0, &device, &level,
                                  nullptr) == S_OK,
          "create device-only stub");
    if (device == nullptr) return;

    ID3D11DeviceContext* context = nullptr;
    device->GetImmediateContext(&context);
    Check(context != nullptr, "device-only stub creates context on demand");
    if (context == nullptr) return;
    ID3D11Device* from_context = nullptr;
    context->GetDevice(&from_context);
    Check(from_context == device, "device-only context returns device");

    device->Release();
    context->Release();
    if (from_context != nullptr) from_context->Release();
}

void TestContextOnlyLifetime() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL level = static_cast<D3D_FEATURE_LEVEL>(0);
    Check(dxfix::CreateStubDevice(D3D_FEATURE_LEVEL_11_1, 0, nullptr, &level,
                                  &context) == S_OK,
          "create context-only stub");
    if (context == nullptr) return;

    context->GetDevice(&device);
    Check(device != nullptr, "context-only stub returns device");
    if (device == nullptr) {
        context->Release();
        return;
    }
    ID3D11DeviceContext* second_context = nullptr;
    device->GetImmediateContext(&second_context);
    Check(second_context == context, "device returns original context");

    context->Release();
    device->Release();
    if (second_context != nullptr) second_context->Release();
}

void TestProbeWithoutObjects() {
    D3D_FEATURE_LEVEL level = static_cast<D3D_FEATURE_LEVEL>(0);
    Check(dxfix::CreateStubDevice(D3D_FEATURE_LEVEL_11_0, 0, nullptr, &level,
                                  nullptr) == S_FALSE,
          "probe without objects returns S_FALSE");
    Check(level == D3D_FEATURE_LEVEL_11_0, "probe reports requested level");
}

void TestDeviceWrapper() {
    ID3D11Device* real = nullptr;
    ID3D11DeviceContext* real_context = nullptr;
    D3D_FEATURE_LEVEL actual = static_cast<D3D_FEATURE_LEVEL>(0);
    Check(dxfix::CreateStubDevice(D3D_FEATURE_LEVEL_10_0, 0, &real, &actual,
                                  &real_context) == S_OK,
          "create real stub for wrapper test");
    if (real == nullptr || real_context == nullptr) return;

    // DeviceWrapper takes ownership of the real device reference.
    auto* wrapped = new dxfix::DeviceWrapper(real, D3D_FEATURE_LEVEL_11_0);
    ID3D11DeviceContext* wrapped_context = nullptr;
    wrapped->GetImmediateContext(&wrapped_context);
    Check(wrapped_context != nullptr, "wrapper creates context wrapper");
    Check(wrapped->GetFeatureLevel() == D3D_FEATURE_LEVEL_11_0,
          "wrapper reports requested feature level");
    if (wrapped_context == nullptr) {
        real_context->Release();
        wrapped->Release();
        return;
    }

    ID3D11Device* from_context = nullptr;
    wrapped_context->GetDevice(&from_context);
    Check(from_context == wrapped, "context wrapper preserves device wrapper");

    const GUID unsupported = {0x13371337, 0x1337, 0x1337,
        {0x13, 0x37, 0x13, 0x37, 0x13, 0x37, 0x13, 0x37}};
    void* unsupported_output = reinterpret_cast<void*>(static_cast<uintptr_t>(1));
    Check(wrapped->QueryInterface(unsupported, &unsupported_output) == E_NOINTERFACE &&
              unsupported_output == nullptr,
          "device wrapper does not leak real device through QueryInterface");
    unsupported_output = reinterpret_cast<void*>(static_cast<uintptr_t>(1));
    Check(wrapped_context->QueryInterface(unsupported, &unsupported_output) == E_NOINTERFACE &&
              unsupported_output == nullptr,
          "context wrapper does not leak real context through QueryInterface");

    ID3D11DeviceContext* deferred = nullptr;
    Check(wrapped->CreateDeferredContext(0, &deferred) == E_FAIL &&
              deferred == nullptr,
          "deferred-context failure preserves null output");

    real_context->Release();
    wrapped_context->Release();
    if (from_context != nullptr) from_context->Release();
    wrapped->Release();
}

}  // namespace

int main() {
    TestStubLifetime();
    TestStubReleaseOrders();
    TestStubOutputArrays();
    TestDeviceOnlyLifetime();
    TestContextOnlyLifetime();
    TestProbeWithoutObjects();
    TestDeviceWrapper();
    if (failures != 0) {
        std::cerr << failures << " COM test(s) failed\n";
        return 1;
    }
    std::cout << "All COM tests passed\n";
    return 0;
}
