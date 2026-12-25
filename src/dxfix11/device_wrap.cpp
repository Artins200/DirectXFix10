#include "device_wrap.h"

#include <new>

#include "context_wrap.h"

namespace dxfix {
namespace {
constexpr GUID kIID_IUnknown = {0x00000000, 0x0000, 0x0000, {0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
constexpr GUID kIID_ID3D11Device = {0xdb6f6ddb, 0xac77, 0x4e88, {0x82,0x53,0x81,0x9d,0xf9,0xbb,0xf1,0x40}};
}
DeviceWrapper::DeviceWrapper(ID3D11Device* real, D3D_FEATURE_LEVEL report) : real_(real), report_(report) {}
DeviceWrapper::~DeviceWrapper() {
    if (real_ != nullptr) real_->Release();
}
HRESULT STDMETHODCALLTYPE DeviceWrapper::QueryInterface(REFIID riid, void** ppv) {
    if (ppv == nullptr) return E_POINTER;
    *ppv = nullptr;
    if (IsEqualGUID(riid, kIID_IUnknown) || IsEqualGUID(riid, kIID_ID3D11Device)) {
        *ppv = static_cast<ID3D11Device*>(this); AddRef(); return S_OK;
    }
    // Do not expose the real device through a derived interface: its
    // GetImmediateContext()/GetDevice() methods would bypass this wrapper.
    return E_NOINTERFACE;
}
ULONG STDMETHODCALLTYPE DeviceWrapper::AddRef() { return ++refs_; }
ULONG STDMETHODCALLTYPE DeviceWrapper::Release() {
    const ULONG r = --refs_;
    if (r == 0) delete this;
    return r;
}
HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateBuffer(const D3D11_BUFFER_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Buffer **ppBuffer) {
        return real_->CreateBuffer(pDesc, pInitialData, ppBuffer);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateTexture1D(const D3D11_TEXTURE1D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture1D **ppTexture1D) {
        return real_->CreateTexture1D(pDesc, pInitialData, ppTexture1D);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateTexture2D(const D3D11_TEXTURE2D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture2D **ppTexture2D) {
        return real_->CreateTexture2D(pDesc, pInitialData, ppTexture2D);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateTexture3D(const D3D11_TEXTURE3D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture3D **ppTexture3D) {
        return real_->CreateTexture3D(pDesc, pInitialData, ppTexture3D);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateShaderResourceView(ID3D11Resource *pResource, const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc, ID3D11ShaderResourceView **ppSRView) {
        return real_->CreateShaderResourceView(pResource, pDesc, ppSRView);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateUnorderedAccessView(ID3D11Resource *pResource, const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc, ID3D11UnorderedAccessView **ppUAView) {
        return real_->CreateUnorderedAccessView(pResource, pDesc, ppUAView);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateRenderTargetView(ID3D11Resource *pResource, const D3D11_RENDER_TARGET_VIEW_DESC *pDesc, ID3D11RenderTargetView **ppRTView) {
        return real_->CreateRenderTargetView(pResource, pDesc, ppRTView);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateDepthStencilView(ID3D11Resource *pResource, const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc, ID3D11DepthStencilView **ppDepthStencilView) {
        return real_->CreateDepthStencilView(pResource, pDesc, ppDepthStencilView);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateInputLayout(const D3D11_INPUT_ELEMENT_DESC *pInputElementDescs, UINT NumElements, const void *pShaderBytecodeWithInputSignature, SIZE_T BytecodeLength, ID3D11InputLayout **ppInputLayout) {
        return real_->CreateInputLayout(pInputElementDescs, NumElements, pShaderBytecodeWithInputSignature, BytecodeLength, ppInputLayout);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateVertexShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11VertexShader **ppVertexShader) {
        return real_->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppVertexShader);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateGeometryShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11GeometryShader **ppGeometryShader) {
        return real_->CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppGeometryShader);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateGeometryShaderWithStreamOutput(const void *pShaderBytecode, SIZE_T BytecodeLength, const D3D11_SO_DECLARATION_ENTRY *pSODeclaration, UINT NumEntries, const UINT *pBufferStrides, UINT NumStrides, UINT RasterizedStream, ID3D11ClassLinkage *pClassLinkage, ID3D11GeometryShader **ppGeometryShader) {
        return real_->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, ppGeometryShader);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreatePixelShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11PixelShader **ppPixelShader) {
        return real_->CreatePixelShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppPixelShader);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateHullShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11HullShader **ppHullShader) {
        return real_->CreateHullShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppHullShader);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateDomainShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11DomainShader **ppDomainShader) {
        return real_->CreateDomainShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppDomainShader);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateComputeShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11ComputeShader **ppComputeShader) {
        return real_->CreateComputeShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppComputeShader);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateClassLinkage(ID3D11ClassLinkage **ppLinkage) {
        return real_->CreateClassLinkage(ppLinkage);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateBlendState(const D3D11_BLEND_DESC *pBlendStateDesc, ID3D11BlendState **ppBlendState) {
        return real_->CreateBlendState(pBlendStateDesc, ppBlendState);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateDepthStencilState(const D3D11_DEPTH_STENCIL_DESC *pDepthStencilDesc, ID3D11DepthStencilState **ppDepthStencilState) {
        return real_->CreateDepthStencilState(pDepthStencilDesc, ppDepthStencilState);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateRasterizerState(const D3D11_RASTERIZER_DESC *pRasterizerDesc, ID3D11RasterizerState **ppRasterizerState) {
        return real_->CreateRasterizerState(pRasterizerDesc, ppRasterizerState);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateSamplerState(const D3D11_SAMPLER_DESC *pSamplerDesc, ID3D11SamplerState **ppSamplerState) {
        return real_->CreateSamplerState(pSamplerDesc, ppSamplerState);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateQuery(const D3D11_QUERY_DESC *pQueryDesc, ID3D11Query **ppQuery) {
        return real_->CreateQuery(pQueryDesc, ppQuery);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreatePredicate(const D3D11_QUERY_DESC *pPredicateDesc, ID3D11Predicate **ppPredicate) {
        return real_->CreatePredicate(pPredicateDesc, ppPredicate);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateCounter(const D3D11_COUNTER_DESC *pCounterDesc, ID3D11Counter **ppCounter) {
        return real_->CreateCounter(pCounterDesc, ppCounter);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CreateDeferredContext(UINT ContextFlags, ID3D11DeviceContext **ppDeferredContext) {
    if (ppDeferredContext == nullptr) {
        return real_->CreateDeferredContext(ContextFlags, nullptr);
    }
    *ppDeferredContext = nullptr;
    ID3D11DeviceContext* real_context = nullptr;
    const HRESULT hr = real_->CreateDeferredContext(ContextFlags, &real_context);
    if (FAILED(hr)) {
        if (real_context != nullptr) real_context->Release();
        return hr;
    }
    if (real_context == nullptr) return E_FAIL;
    auto* wrapper = new (std::nothrow) ContextWrapper(real_context, this);
    if (wrapper == nullptr) {
        real_context->Release();
        return E_OUTOFMEMORY;
    }
    *ppDeferredContext = wrapper;
    return hr;
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::OpenSharedResource(HANDLE hResource, REFIID ReturnedInterface, void **ppResource) {
        return real_->OpenSharedResource(hResource, ReturnedInterface, ppResource);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CheckFormatSupport(DXGI_FORMAT Format, UINT *pFormatSupport) {
        return real_->CheckFormatSupport(Format, pFormatSupport);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CheckMultisampleQualityLevels(DXGI_FORMAT Format, UINT SampleCount, UINT *pNumQualityLevels) {
        return real_->CheckMultisampleQualityLevels(Format, SampleCount, pNumQualityLevels);
}

void STDMETHODCALLTYPE DeviceWrapper::CheckCounterInfo(D3D11_COUNTER_INFO *pCounterInfo) {
        real_->CheckCounterInfo(pCounterInfo);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CheckCounter(const D3D11_COUNTER_DESC *pDesc, D3D11_COUNTER_TYPE *pType, UINT *pActiveCounters, LPSTR szName, UINT *pNameLength, LPSTR szUnits, UINT *pUnitsLength, LPSTR szDescription, UINT *pDescriptionLength) {
        return real_->CheckCounter(pDesc, pType, pActiveCounters, szName, pNameLength, szUnits, pUnitsLength, szDescription, pDescriptionLength);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::CheckFeatureSupport(D3D11_FEATURE Feature, void *pFeatureSupportData, UINT FeatureSupportDataSize) {
        return real_->CheckFeatureSupport(Feature, pFeatureSupportData, FeatureSupportDataSize);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::GetPrivateData(REFGUID guid, UINT *pDataSize, void *pData) {
        return real_->GetPrivateData(guid, pDataSize, pData);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::SetPrivateData(REFGUID guid, UINT DataSize, const void *pData) {
        return real_->SetPrivateData(guid, DataSize, pData);
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::SetPrivateDataInterface(REFGUID guid, const IUnknown *pData) {
        return real_->SetPrivateDataInterface(guid, pData);
}

D3D_FEATURE_LEVEL STDMETHODCALLTYPE DeviceWrapper::GetFeatureLevel() {
        return report_;
}

UINT STDMETHODCALLTYPE DeviceWrapper::GetCreationFlags() {
        return real_->GetCreationFlags();
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::GetDeviceRemovedReason() {
        return real_->GetDeviceRemovedReason();
}

void STDMETHODCALLTYPE DeviceWrapper::GetImmediateContext(ID3D11DeviceContext **ppImmediateContext) {
    if (ppImmediateContext == nullptr) return;
    ID3D11DeviceContext* real_context = nullptr;
    real_->GetImmediateContext(&real_context);
    if (real_context == nullptr) {
        *ppImmediateContext = nullptr;
        return;
    }
    auto* wrapper = new (std::nothrow) ContextWrapper(real_context, this);
    if (wrapper == nullptr) {
        real_context->Release();
        *ppImmediateContext = nullptr;
        return;
    }
    *ppImmediateContext = wrapper;
}

HRESULT STDMETHODCALLTYPE DeviceWrapper::SetExceptionMode(UINT RaiseFlags) {
        return real_->SetExceptionMode(RaiseFlags);
}

UINT STDMETHODCALLTYPE DeviceWrapper::GetExceptionMode() {
        return real_->GetExceptionMode();
}
}  // namespace dxfix
