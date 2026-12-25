#include "stub_device.h"
#include <atomic>
#include <new>

namespace dxfix {
namespace {
class StubDevice;
class StubContext;

// Both fallback interfaces are views of one shared lifetime.  refs counts
// every public reference to either view.  The objects are deleted only when
// the last reference to either view is released; an object whose own public
// reference count reached zero can therefore still be returned by the peer's
// GetDevice/GetImmediateContext without a dangling pointer.
struct StubLifetime {
    std::atomic<ULONG> refs{0};
    StubDevice* device = nullptr;
    StubContext* context = nullptr;
    ULONG AddRef();
    ULONG Release();
    void Destroy();
};

constexpr GUID kIID_IUnknown = {0x00000000, 0x0000, 0x0000, {0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
constexpr GUID kIID_ID3D11Device = {0xdb6f6ddb, 0xac77, 0x4e88, {0x82,0x53,0x81,0x9d,0xf9,0xbb,0xf1,0x40}};
constexpr GUID kIID_ID3D11DeviceChild = {0x1841e5c8, 0x16b0, 0x489b, {0xBC,0xC8,0x44,0xCF,0xB0,0xD5,0xDE,0xAE}};
constexpr GUID kIID_ID3D11DeviceContext = {0xc0bfa96c, 0xe089, 0x44fb, {0x8E,0xAF,0x26,0xF8,0x79,0x61,0x90,0xDA}};

template <typename T>
void ClearPointers(T** values, UINT count) {
    if (values == nullptr) return;
    for (UINT i = 0; i < count; ++i) values[i] = nullptr;
}

template <typename T>
void ZeroValues(T* values, UINT count) {
    if (values == nullptr) return;
    for (UINT i = 0; i < count; ++i) values[i] = T{};
}

class StubDevice final : public ID3D11Device {
public:
    StubDevice(StubLifetime* lifetime, D3D_FEATURE_LEVEL fl, UINT flags)
        : lifetime_(lifetime), fl_(fl), flags_(flags) {}
    ~StubDevice();
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override;
    ULONG STDMETHODCALLTYPE AddRef() override;
    ULONG STDMETHODCALLTYPE Release() override;
    HRESULT STDMETHODCALLTYPE CreateBuffer(const D3D11_BUFFER_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Buffer **ppBuffer) override;
    HRESULT STDMETHODCALLTYPE CreateTexture1D(const D3D11_TEXTURE1D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture1D **ppTexture1D) override;
    HRESULT STDMETHODCALLTYPE CreateTexture2D(const D3D11_TEXTURE2D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture2D **ppTexture2D) override;
    HRESULT STDMETHODCALLTYPE CreateTexture3D(const D3D11_TEXTURE3D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture3D **ppTexture3D) override;
    HRESULT STDMETHODCALLTYPE CreateShaderResourceView(ID3D11Resource *pResource, const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc, ID3D11ShaderResourceView **ppSRView) override;
    HRESULT STDMETHODCALLTYPE CreateUnorderedAccessView(ID3D11Resource *pResource, const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc, ID3D11UnorderedAccessView **ppUAView) override;
    HRESULT STDMETHODCALLTYPE CreateRenderTargetView(ID3D11Resource *pResource, const D3D11_RENDER_TARGET_VIEW_DESC *pDesc, ID3D11RenderTargetView **ppRTView) override;
    HRESULT STDMETHODCALLTYPE CreateDepthStencilView(ID3D11Resource *pResource, const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc, ID3D11DepthStencilView **ppDepthStencilView) override;
    HRESULT STDMETHODCALLTYPE CreateInputLayout(const D3D11_INPUT_ELEMENT_DESC *pInputElementDescs, UINT NumElements, const void *pShaderBytecodeWithInputSignature, SIZE_T BytecodeLength, ID3D11InputLayout **ppInputLayout) override;
    HRESULT STDMETHODCALLTYPE CreateVertexShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11VertexShader **ppVertexShader) override;
    HRESULT STDMETHODCALLTYPE CreateGeometryShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11GeometryShader **ppGeometryShader) override;
    HRESULT STDMETHODCALLTYPE CreateGeometryShaderWithStreamOutput(const void *pShaderBytecode, SIZE_T BytecodeLength, const D3D11_SO_DECLARATION_ENTRY *pSODeclaration, UINT NumEntries, const UINT *pBufferStrides, UINT NumStrides, UINT RasterizedStream, ID3D11ClassLinkage *pClassLinkage, ID3D11GeometryShader **ppGeometryShader) override;
    HRESULT STDMETHODCALLTYPE CreatePixelShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11PixelShader **ppPixelShader) override;
    HRESULT STDMETHODCALLTYPE CreateHullShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11HullShader **ppHullShader) override;
    HRESULT STDMETHODCALLTYPE CreateDomainShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11DomainShader **ppDomainShader) override;
    HRESULT STDMETHODCALLTYPE CreateComputeShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11ComputeShader **ppComputeShader) override;
    HRESULT STDMETHODCALLTYPE CreateClassLinkage(ID3D11ClassLinkage **ppLinkage) override;
    HRESULT STDMETHODCALLTYPE CreateBlendState(const D3D11_BLEND_DESC *pBlendStateDesc, ID3D11BlendState **ppBlendState) override;
    HRESULT STDMETHODCALLTYPE CreateDepthStencilState(const D3D11_DEPTH_STENCIL_DESC *pDepthStencilDesc, ID3D11DepthStencilState **ppDepthStencilState) override;
    HRESULT STDMETHODCALLTYPE CreateRasterizerState(const D3D11_RASTERIZER_DESC *pRasterizerDesc, ID3D11RasterizerState **ppRasterizerState) override;
    HRESULT STDMETHODCALLTYPE CreateSamplerState(const D3D11_SAMPLER_DESC *pSamplerDesc, ID3D11SamplerState **ppSamplerState) override;
    HRESULT STDMETHODCALLTYPE CreateQuery(const D3D11_QUERY_DESC *pQueryDesc, ID3D11Query **ppQuery) override;
    HRESULT STDMETHODCALLTYPE CreatePredicate(const D3D11_QUERY_DESC *pPredicateDesc, ID3D11Predicate **ppPredicate) override;
    HRESULT STDMETHODCALLTYPE CreateCounter(const D3D11_COUNTER_DESC *pCounterDesc, ID3D11Counter **ppCounter) override;
    HRESULT STDMETHODCALLTYPE CreateDeferredContext(UINT ContextFlags, ID3D11DeviceContext **ppDeferredContext) override;
    HRESULT STDMETHODCALLTYPE OpenSharedResource(HANDLE hResource, REFIID ReturnedInterface, void **ppResource) override;
    HRESULT STDMETHODCALLTYPE CheckFormatSupport(DXGI_FORMAT Format, UINT *pFormatSupport) override;
    HRESULT STDMETHODCALLTYPE CheckMultisampleQualityLevels(DXGI_FORMAT Format, UINT SampleCount, UINT *pNumQualityLevels) override;
    void STDMETHODCALLTYPE CheckCounterInfo(D3D11_COUNTER_INFO *pCounterInfo) override;
    HRESULT STDMETHODCALLTYPE CheckCounter(const D3D11_COUNTER_DESC *pDesc, D3D11_COUNTER_TYPE *pType, UINT *pActiveCounters, LPSTR szName, UINT *pNameLength, LPSTR szUnits, UINT *pUnitsLength, LPSTR szDescription, UINT *pDescriptionLength) override;
    HRESULT STDMETHODCALLTYPE CheckFeatureSupport(D3D11_FEATURE Feature, void *pFeatureSupportData, UINT FeatureSupportDataSize) override;
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID guid, UINT *pDataSize, void *pData) override;
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID guid, UINT DataSize, const void *pData) override;
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID guid, const IUnknown *pData) override;
    D3D_FEATURE_LEVEL STDMETHODCALLTYPE GetFeatureLevel() override;
    UINT STDMETHODCALLTYPE GetCreationFlags() override;
    HRESULT STDMETHODCALLTYPE GetDeviceRemovedReason() override;
    void STDMETHODCALLTYPE GetImmediateContext(ID3D11DeviceContext **ppImmediateContext) override;
    HRESULT STDMETHODCALLTYPE SetExceptionMode(UINT RaiseFlags) override;
    UINT STDMETHODCALLTYPE GetExceptionMode() override;
private:
    StubLifetime* lifetime_;
    D3D_FEATURE_LEVEL fl_;
    UINT flags_;
};
class StubContext final : public ID3D11DeviceContext {
public:
    explicit StubContext(StubLifetime* lifetime) : lifetime_(lifetime) {}
    ~StubContext() = default;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override;
    ULONG STDMETHODCALLTYPE AddRef() override;
    ULONG STDMETHODCALLTYPE Release() override;
    void STDMETHODCALLTYPE GetDevice(ID3D11Device **ppDevice) override;
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID guid, UINT *pDataSize, void *pData) override;
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID guid, UINT DataSize, const void *pData) override;
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID guid, const IUnknown *pData) override;
    void STDMETHODCALLTYPE VSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) override;
    void STDMETHODCALLTYPE PSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) override;
    void STDMETHODCALLTYPE PSSetShader(ID3D11PixelShader *pPixelShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) override;
    void STDMETHODCALLTYPE PSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) override;
    void STDMETHODCALLTYPE VSSetShader(ID3D11VertexShader *pVertexShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) override;
    void STDMETHODCALLTYPE DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation) override;
    void STDMETHODCALLTYPE Draw(UINT VertexCount, UINT StartVertexLocation) override;
    HRESULT STDMETHODCALLTYPE Map(ID3D11Resource *pResource, UINT Subresource, D3D11_MAP MapType, UINT MapFlags, D3D11_MAPPED_SUBRESOURCE *pMappedResource) override;
    void STDMETHODCALLTYPE Unmap(ID3D11Resource *pResource, UINT Subresource) override;
    void STDMETHODCALLTYPE PSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) override;
    void STDMETHODCALLTYPE IASetInputLayout(ID3D11InputLayout *pInputLayout) override;
    void STDMETHODCALLTYPE IASetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppVertexBuffers, const UINT *pStrides, const UINT *pOffsets) override;
    void STDMETHODCALLTYPE IASetIndexBuffer(ID3D11Buffer *pIndexBuffer, DXGI_FORMAT Format, UINT Offset) override;
    void STDMETHODCALLTYPE DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation) override;
    void STDMETHODCALLTYPE DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation) override;
    void STDMETHODCALLTYPE GSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) override;
    void STDMETHODCALLTYPE GSSetShader(ID3D11GeometryShader *pShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) override;
    void STDMETHODCALLTYPE IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY Topology) override;
    void STDMETHODCALLTYPE VSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) override;
    void STDMETHODCALLTYPE VSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) override;
    void STDMETHODCALLTYPE Begin(ID3D11Asynchronous *pAsync) override;
    void STDMETHODCALLTYPE End(ID3D11Asynchronous *pAsync) override;
    HRESULT STDMETHODCALLTYPE GetData(ID3D11Asynchronous *pAsync, void *pData, UINT DataSize, UINT GetDataFlags) override;
    void STDMETHODCALLTYPE SetPredication(ID3D11Predicate *pPredicate, WINBOOL PredicateValue) override;
    void STDMETHODCALLTYPE GSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) override;
    void STDMETHODCALLTYPE GSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) override;
    void STDMETHODCALLTYPE OMSetRenderTargets(UINT NumViews, ID3D11RenderTargetView *const *ppRenderTargetViews, ID3D11DepthStencilView *pDepthStencilView) override;
    void STDMETHODCALLTYPE OMSetRenderTargetsAndUnorderedAccessViews(UINT NumRTVs, ID3D11RenderTargetView *const *ppRenderTargetViews, ID3D11DepthStencilView *pDepthStencilView, UINT UAVStartSlot, UINT NumUAVs, ID3D11UnorderedAccessView *const *ppUnorderedAccessViews, const UINT *pUAVInitialCounts) override;
    void STDMETHODCALLTYPE OMSetBlendState(ID3D11BlendState *pBlendState, const FLOAT BlendFactor[4], UINT SampleMask) override;
    void STDMETHODCALLTYPE OMSetDepthStencilState(ID3D11DepthStencilState *pDepthStencilState, UINT StencilRef) override;
    void STDMETHODCALLTYPE SOSetTargets(UINT NumBuffers, ID3D11Buffer *const *ppSOTargets, const UINT *pOffsets) override;
    void STDMETHODCALLTYPE DrawAuto() override;
    void STDMETHODCALLTYPE DrawIndexedInstancedIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) override;
    void STDMETHODCALLTYPE DrawInstancedIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) override;
    void STDMETHODCALLTYPE Dispatch(UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ) override;
    void STDMETHODCALLTYPE DispatchIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) override;
    void STDMETHODCALLTYPE RSSetState(ID3D11RasterizerState *pRasterizerState) override;
    void STDMETHODCALLTYPE RSSetViewports(UINT NumViewports, const D3D11_VIEWPORT *pViewports) override;
    void STDMETHODCALLTYPE RSSetScissorRects(UINT NumRects, const D3D11_RECT *pRects) override;
    void STDMETHODCALLTYPE CopySubresourceRegion(ID3D11Resource *pDstResource, UINT DstSubresource, UINT DstX, UINT DstY, UINT DstZ, ID3D11Resource *pSrcResource, UINT SrcSubresource, const D3D11_BOX *pSrcBox) override;
    void STDMETHODCALLTYPE CopyResource(ID3D11Resource *pDstResource, ID3D11Resource *pSrcResource) override;
    void STDMETHODCALLTYPE UpdateSubresource(ID3D11Resource *pDstResource, UINT DstSubresource, const D3D11_BOX *pDstBox, const void *pSrcData, UINT SrcRowPitch, UINT SrcDepthPitch) override;
    void STDMETHODCALLTYPE CopyStructureCount(ID3D11Buffer *pDstBuffer, UINT DstAlignedByteOffset, ID3D11UnorderedAccessView *pSrcView) override;
    void STDMETHODCALLTYPE ClearRenderTargetView(ID3D11RenderTargetView *pRenderTargetView, const FLOAT ColorRGBA[4]) override;
    void STDMETHODCALLTYPE ClearUnorderedAccessViewUint(ID3D11UnorderedAccessView *pUnorderedAccessView, const UINT Values[4]) override;
    void STDMETHODCALLTYPE ClearUnorderedAccessViewFloat(ID3D11UnorderedAccessView *pUnorderedAccessView, const FLOAT Values[4]) override;
    void STDMETHODCALLTYPE ClearDepthStencilView(ID3D11DepthStencilView *pDepthStencilView, UINT ClearFlags, FLOAT Depth, UINT8 Stencil) override;
    void STDMETHODCALLTYPE GenerateMips(ID3D11ShaderResourceView *pShaderResourceView) override;
    void STDMETHODCALLTYPE SetResourceMinLOD(ID3D11Resource *pResource, FLOAT MinLOD) override;
    FLOAT STDMETHODCALLTYPE GetResourceMinLOD(ID3D11Resource *pResource) override;
    void STDMETHODCALLTYPE ResolveSubresource(ID3D11Resource *pDstResource, UINT DstSubresource, ID3D11Resource *pSrcResource, UINT SrcSubresource, DXGI_FORMAT Format) override;
    void STDMETHODCALLTYPE ExecuteCommandList(ID3D11CommandList *pCommandList, WINBOOL RestoreContextState) override;
    void STDMETHODCALLTYPE HSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) override;
    void STDMETHODCALLTYPE HSSetShader(ID3D11HullShader *pHullShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) override;
    void STDMETHODCALLTYPE HSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) override;
    void STDMETHODCALLTYPE HSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) override;
    void STDMETHODCALLTYPE DSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) override;
    void STDMETHODCALLTYPE DSSetShader(ID3D11DomainShader *pDomainShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) override;
    void STDMETHODCALLTYPE DSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) override;
    void STDMETHODCALLTYPE DSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) override;
    void STDMETHODCALLTYPE CSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) override;
    void STDMETHODCALLTYPE CSSetUnorderedAccessViews(UINT StartSlot, UINT NumUAVs, ID3D11UnorderedAccessView *const *ppUnorderedAccessViews, const UINT *pUAVInitialCounts) override;
    void STDMETHODCALLTYPE CSSetShader(ID3D11ComputeShader *pComputeShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) override;
    void STDMETHODCALLTYPE CSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) override;
    void STDMETHODCALLTYPE CSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) override;
    void STDMETHODCALLTYPE VSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) override;
    void STDMETHODCALLTYPE PSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) override;
    void STDMETHODCALLTYPE PSGetShader(ID3D11PixelShader **ppPixelShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) override;
    void STDMETHODCALLTYPE PSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) override;
    void STDMETHODCALLTYPE VSGetShader(ID3D11VertexShader **ppVertexShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) override;
    void STDMETHODCALLTYPE PSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) override;
    void STDMETHODCALLTYPE IAGetInputLayout(ID3D11InputLayout **ppInputLayout) override;
    void STDMETHODCALLTYPE IAGetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppVertexBuffers, UINT *pStrides, UINT *pOffsets) override;
    void STDMETHODCALLTYPE IAGetIndexBuffer(ID3D11Buffer **pIndexBuffer, DXGI_FORMAT *Format, UINT *Offset) override;
    void STDMETHODCALLTYPE GSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) override;
    void STDMETHODCALLTYPE GSGetShader(ID3D11GeometryShader **ppGeometryShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) override;
    void STDMETHODCALLTYPE IAGetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY *pTopology) override;
    void STDMETHODCALLTYPE VSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) override;
    void STDMETHODCALLTYPE VSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) override;
    void STDMETHODCALLTYPE GetPredication(ID3D11Predicate **ppPredicate, WINBOOL *pPredicateValue) override;
    void STDMETHODCALLTYPE GSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) override;
    void STDMETHODCALLTYPE GSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) override;
    void STDMETHODCALLTYPE OMGetRenderTargets(UINT NumViews, ID3D11RenderTargetView **ppRenderTargetViews, ID3D11DepthStencilView **ppDepthStencilView) override;
    void STDMETHODCALLTYPE OMGetRenderTargetsAndUnorderedAccessViews(UINT NumRTVs, ID3D11RenderTargetView **ppRenderTargetViews, ID3D11DepthStencilView **ppDepthStencilView, UINT UAVStartSlot, UINT NumUAVs, ID3D11UnorderedAccessView **ppUnorderedAccessViews) override;
    void STDMETHODCALLTYPE OMGetBlendState(ID3D11BlendState **ppBlendState, FLOAT BlendFactor[4], UINT *pSampleMask) override;
    void STDMETHODCALLTYPE OMGetDepthStencilState(ID3D11DepthStencilState **ppDepthStencilState, UINT *pStencilRef) override;
    void STDMETHODCALLTYPE SOGetTargets(UINT NumBuffers, ID3D11Buffer **ppSOTargets) override;
    void STDMETHODCALLTYPE RSGetState(ID3D11RasterizerState **ppRasterizerState) override;
    void STDMETHODCALLTYPE RSGetViewports(UINT *pNumViewports, D3D11_VIEWPORT *pViewports) override;
    void STDMETHODCALLTYPE RSGetScissorRects(UINT *pNumRects, D3D11_RECT *pRects) override;
    void STDMETHODCALLTYPE HSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) override;
    void STDMETHODCALLTYPE HSGetShader(ID3D11HullShader **ppHullShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) override;
    void STDMETHODCALLTYPE HSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) override;
    void STDMETHODCALLTYPE HSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) override;
    void STDMETHODCALLTYPE DSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) override;
    void STDMETHODCALLTYPE DSGetShader(ID3D11DomainShader **ppDomainShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) override;
    void STDMETHODCALLTYPE DSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) override;
    void STDMETHODCALLTYPE DSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) override;
    void STDMETHODCALLTYPE CSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) override;
    void STDMETHODCALLTYPE CSGetUnorderedAccessViews(UINT StartSlot, UINT NumUAVs, ID3D11UnorderedAccessView **ppUnorderedAccessViews) override;
    void STDMETHODCALLTYPE CSGetShader(ID3D11ComputeShader **ppComputeShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) override;
    void STDMETHODCALLTYPE CSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) override;
    void STDMETHODCALLTYPE CSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) override;
    void STDMETHODCALLTYPE ClearState() override;
    void STDMETHODCALLTYPE Flush() override;
    D3D11_DEVICE_CONTEXT_TYPE STDMETHODCALLTYPE GetType() override;
    UINT STDMETHODCALLTYPE GetContextFlags() override;
    HRESULT STDMETHODCALLTYPE FinishCommandList(WINBOOL RestoreDeferredContextState, ID3D11CommandList **ppCommandList) override;
private:
    StubLifetime* lifetime_;
};

ULONG StubLifetime::AddRef() { return ++refs; }
ULONG StubLifetime::Release() {
    const ULONG remaining = --refs;
    if (remaining == 0) Destroy();
    return remaining;
}
void StubLifetime::Destroy() {
    StubDevice* old_device = device;
    StubContext* old_context = context;
    device = nullptr;
    context = nullptr;
    delete old_device;
    delete old_context;
    delete this;
}

StubDevice::~StubDevice() = default;
HRESULT STDMETHODCALLTYPE StubDevice::QueryInterface(REFIID riid, void** ppv) {
    if (ppv == nullptr) return E_POINTER;
    *ppv = nullptr;
    if (IsEqualGUID(riid, kIID_IUnknown) || IsEqualGUID(riid, kIID_ID3D11Device)) {
        *ppv = static_cast<ID3D11Device*>(this); AddRef(); return S_OK;
    }
    return E_NOINTERFACE;
}
ULONG STDMETHODCALLTYPE StubDevice::AddRef() {
    return lifetime_->AddRef();
}
ULONG STDMETHODCALLTYPE StubDevice::Release() {
    return lifetime_->Release();
}
HRESULT STDMETHODCALLTYPE StubDevice::CreateBuffer(const D3D11_BUFFER_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Buffer **ppBuffer) {
        if (ppBuffer != nullptr) *ppBuffer = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateTexture1D(const D3D11_TEXTURE1D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture1D **ppTexture1D) {
        if (ppTexture1D != nullptr) *ppTexture1D = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateTexture2D(const D3D11_TEXTURE2D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture2D **ppTexture2D) {
        if (ppTexture2D != nullptr) *ppTexture2D = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateTexture3D(const D3D11_TEXTURE3D_DESC *pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData, ID3D11Texture3D **ppTexture3D) {
        if (ppTexture3D != nullptr) *ppTexture3D = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateShaderResourceView(ID3D11Resource *pResource, const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc, ID3D11ShaderResourceView **ppSRView) {
        if (ppSRView != nullptr) *ppSRView = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateUnorderedAccessView(ID3D11Resource *pResource, const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc, ID3D11UnorderedAccessView **ppUAView) {
        if (ppUAView != nullptr) *ppUAView = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateRenderTargetView(ID3D11Resource *pResource, const D3D11_RENDER_TARGET_VIEW_DESC *pDesc, ID3D11RenderTargetView **ppRTView) {
        if (ppRTView != nullptr) *ppRTView = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateDepthStencilView(ID3D11Resource *pResource, const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc, ID3D11DepthStencilView **ppDepthStencilView) {
        if (ppDepthStencilView != nullptr) *ppDepthStencilView = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateInputLayout(const D3D11_INPUT_ELEMENT_DESC *pInputElementDescs, UINT NumElements, const void *pShaderBytecodeWithInputSignature, SIZE_T BytecodeLength, ID3D11InputLayout **ppInputLayout) {
        if (ppInputLayout != nullptr) *ppInputLayout = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateVertexShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11VertexShader **ppVertexShader) {
        if (ppVertexShader != nullptr) *ppVertexShader = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateGeometryShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11GeometryShader **ppGeometryShader) {
        if (ppGeometryShader != nullptr) *ppGeometryShader = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateGeometryShaderWithStreamOutput(const void *pShaderBytecode, SIZE_T BytecodeLength, const D3D11_SO_DECLARATION_ENTRY *pSODeclaration, UINT NumEntries, const UINT *pBufferStrides, UINT NumStrides, UINT RasterizedStream, ID3D11ClassLinkage *pClassLinkage, ID3D11GeometryShader **ppGeometryShader) {
        if (ppGeometryShader != nullptr) *ppGeometryShader = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreatePixelShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11PixelShader **ppPixelShader) {
        if (ppPixelShader != nullptr) *ppPixelShader = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateHullShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11HullShader **ppHullShader) {
        if (ppHullShader != nullptr) *ppHullShader = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateDomainShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11DomainShader **ppDomainShader) {
        if (ppDomainShader != nullptr) *ppDomainShader = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateComputeShader(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11ComputeShader **ppComputeShader) {
        if (ppComputeShader != nullptr) *ppComputeShader = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateClassLinkage(ID3D11ClassLinkage **ppLinkage) {
        if (ppLinkage != nullptr) *ppLinkage = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateBlendState(const D3D11_BLEND_DESC *pBlendStateDesc, ID3D11BlendState **ppBlendState) {
        if (ppBlendState != nullptr) *ppBlendState = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateDepthStencilState(const D3D11_DEPTH_STENCIL_DESC *pDepthStencilDesc, ID3D11DepthStencilState **ppDepthStencilState) {
        if (ppDepthStencilState != nullptr) *ppDepthStencilState = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateRasterizerState(const D3D11_RASTERIZER_DESC *pRasterizerDesc, ID3D11RasterizerState **ppRasterizerState) {
        if (ppRasterizerState != nullptr) *ppRasterizerState = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateSamplerState(const D3D11_SAMPLER_DESC *pSamplerDesc, ID3D11SamplerState **ppSamplerState) {
        if (ppSamplerState != nullptr) *ppSamplerState = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateQuery(const D3D11_QUERY_DESC *pQueryDesc, ID3D11Query **ppQuery) {
        if (ppQuery != nullptr) *ppQuery = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreatePredicate(const D3D11_QUERY_DESC *pPredicateDesc, ID3D11Predicate **ppPredicate) {
        if (ppPredicate != nullptr) *ppPredicate = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateCounter(const D3D11_COUNTER_DESC *pCounterDesc, ID3D11Counter **ppCounter) {
        if (ppCounter != nullptr) *ppCounter = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CreateDeferredContext(UINT ContextFlags, ID3D11DeviceContext **ppDeferredContext) {
        if (ppDeferredContext != nullptr) *ppDeferredContext = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::OpenSharedResource(HANDLE hResource, REFIID ReturnedInterface, void **ppResource) {
        if (ppResource != nullptr) *ppResource = nullptr;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CheckFormatSupport(DXGI_FORMAT Format, UINT *pFormatSupport) {
        if (pFormatSupport != nullptr) *pFormatSupport = 0;
        return S_OK;
}

HRESULT STDMETHODCALLTYPE StubDevice::CheckMultisampleQualityLevels(DXGI_FORMAT Format, UINT SampleCount, UINT *pNumQualityLevels) {
        if (pNumQualityLevels != nullptr) *pNumQualityLevels = 0;
        return S_OK;
}

void STDMETHODCALLTYPE StubDevice::CheckCounterInfo(D3D11_COUNTER_INFO *pCounterInfo) {
        if (pCounterInfo != nullptr) *pCounterInfo = {};
}

HRESULT STDMETHODCALLTYPE StubDevice::CheckCounter(const D3D11_COUNTER_DESC *pDesc, D3D11_COUNTER_TYPE *pType, UINT *pActiveCounters, LPSTR szName, UINT *pNameLength, LPSTR szUnits, UINT *pUnitsLength, LPSTR szDescription, UINT *pDescriptionLength) {
        if (pActiveCounters != nullptr) *pActiveCounters = 0;
        if (pNameLength != nullptr) *pNameLength = 0;
        if (pUnitsLength != nullptr) *pUnitsLength = 0;
        if (pDescriptionLength != nullptr) *pDescriptionLength = 0;
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::CheckFeatureSupport(D3D11_FEATURE Feature, void *pFeatureSupportData, UINT FeatureSupportDataSize) {
        return E_FAIL;
}

HRESULT STDMETHODCALLTYPE StubDevice::GetPrivateData(REFGUID guid, UINT *pDataSize, void *pData) {
        if (pDataSize != nullptr) *pDataSize = 0;
        return S_OK;
}

HRESULT STDMETHODCALLTYPE StubDevice::SetPrivateData(REFGUID guid, UINT DataSize, const void *pData) {
        return S_OK;
}

HRESULT STDMETHODCALLTYPE StubDevice::SetPrivateDataInterface(REFGUID guid, const IUnknown *pData) {
        return S_OK;
}

D3D_FEATURE_LEVEL STDMETHODCALLTYPE StubDevice::GetFeatureLevel() {
        return fl_;
}

UINT STDMETHODCALLTYPE StubDevice::GetCreationFlags() {
        return flags_;
}

HRESULT STDMETHODCALLTYPE StubDevice::GetDeviceRemovedReason() {
        return S_OK;
}

void STDMETHODCALLTYPE StubDevice::GetImmediateContext(ID3D11DeviceContext **ppImmediateContext) {
        if (ppImmediateContext == nullptr) return;
        *ppImmediateContext = nullptr;
        if (lifetime_->context != nullptr) {
            *ppImmediateContext = lifetime_->context;
            lifetime_->context->AddRef();
        }
}

HRESULT STDMETHODCALLTYPE StubDevice::SetExceptionMode(UINT RaiseFlags) {
        return S_OK;
}

UINT STDMETHODCALLTYPE StubDevice::GetExceptionMode() {
        return 0;
}
HRESULT STDMETHODCALLTYPE StubContext::QueryInterface(REFIID riid, void** ppv) {
    if (ppv == nullptr) return E_POINTER;
    *ppv = nullptr;
    if (IsEqualGUID(riid, kIID_IUnknown) || IsEqualGUID(riid, kIID_ID3D11DeviceContext) || IsEqualGUID(riid, kIID_ID3D11DeviceChild)) {
        *ppv = static_cast<ID3D11DeviceContext*>(this); AddRef(); return S_OK;
    }
    return E_NOINTERFACE;
}
ULONG STDMETHODCALLTYPE StubContext::AddRef() {
    return lifetime_->AddRef();
}
ULONG STDMETHODCALLTYPE StubContext::Release() {
    return lifetime_->Release();
}
void STDMETHODCALLTYPE StubContext::GetDevice(ID3D11Device **ppDevice) {
        if (ppDevice == nullptr) return;
        *ppDevice = nullptr;
        if (lifetime_->device != nullptr) {
            *ppDevice = lifetime_->device;
            lifetime_->device->AddRef();
        }
}

HRESULT STDMETHODCALLTYPE StubContext::GetPrivateData(REFGUID guid, UINT *pDataSize, void *pData) {
        if (pDataSize != nullptr) *pDataSize = 0;
        return S_OK;
}

HRESULT STDMETHODCALLTYPE StubContext::SetPrivateData(REFGUID guid, UINT DataSize, const void *pData) {
        return S_OK;
}

HRESULT STDMETHODCALLTYPE StubContext::SetPrivateDataInterface(REFGUID guid, const IUnknown *pData) {
        return S_OK;
}
void STDMETHODCALLTYPE StubContext::VSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::PSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::PSSetShader(ID3D11PixelShader *pPixelShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::PSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::VSSetShader(ID3D11VertexShader *pVertexShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::Draw(UINT VertexCount, UINT StartVertexLocation) {
        // Intentionally a no-op.
}

HRESULT STDMETHODCALLTYPE StubContext::Map(ID3D11Resource *pResource, UINT Subresource, D3D11_MAP MapType, UINT MapFlags, D3D11_MAPPED_SUBRESOURCE *pMappedResource) {
        if (pMappedResource != nullptr) *pMappedResource = {};
        return E_FAIL;
}

void STDMETHODCALLTYPE StubContext::Unmap(ID3D11Resource *pResource, UINT Subresource) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::PSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::IASetInputLayout(ID3D11InputLayout *pInputLayout) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::IASetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppVertexBuffers, const UINT *pStrides, const UINT *pOffsets) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::IASetIndexBuffer(ID3D11Buffer *pIndexBuffer, DXGI_FORMAT Format, UINT Offset) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::GSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::GSSetShader(ID3D11GeometryShader *pShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY Topology) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::VSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::VSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::Begin(ID3D11Asynchronous *pAsync) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::End(ID3D11Asynchronous *pAsync) {
        // Intentionally a no-op.
}

HRESULT STDMETHODCALLTYPE StubContext::GetData(ID3D11Asynchronous *pAsync, void *pData, UINT DataSize, UINT GetDataFlags) {
        return E_FAIL;
}

void STDMETHODCALLTYPE StubContext::SetPredication(ID3D11Predicate *pPredicate, WINBOOL PredicateValue) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::GSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::GSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::OMSetRenderTargets(UINT NumViews, ID3D11RenderTargetView *const *ppRenderTargetViews, ID3D11DepthStencilView *pDepthStencilView) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::OMSetRenderTargetsAndUnorderedAccessViews(UINT NumRTVs, ID3D11RenderTargetView *const *ppRenderTargetViews, ID3D11DepthStencilView *pDepthStencilView, UINT UAVStartSlot, UINT NumUAVs, ID3D11UnorderedAccessView *const *ppUnorderedAccessViews, const UINT *pUAVInitialCounts) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::OMSetBlendState(ID3D11BlendState *pBlendState, const FLOAT BlendFactor[4], UINT SampleMask) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::OMSetDepthStencilState(ID3D11DepthStencilState *pDepthStencilState, UINT StencilRef) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::SOSetTargets(UINT NumBuffers, ID3D11Buffer *const *ppSOTargets, const UINT *pOffsets) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DrawAuto() {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DrawIndexedInstancedIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DrawInstancedIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::Dispatch(UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DispatchIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::RSSetState(ID3D11RasterizerState *pRasterizerState) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::RSSetViewports(UINT NumViewports, const D3D11_VIEWPORT *pViewports) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::RSSetScissorRects(UINT NumRects, const D3D11_RECT *pRects) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::CopySubresourceRegion(ID3D11Resource *pDstResource, UINT DstSubresource, UINT DstX, UINT DstY, UINT DstZ, ID3D11Resource *pSrcResource, UINT SrcSubresource, const D3D11_BOX *pSrcBox) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::CopyResource(ID3D11Resource *pDstResource, ID3D11Resource *pSrcResource) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::UpdateSubresource(ID3D11Resource *pDstResource, UINT DstSubresource, const D3D11_BOX *pDstBox, const void *pSrcData, UINT SrcRowPitch, UINT SrcDepthPitch) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::CopyStructureCount(ID3D11Buffer *pDstBuffer, UINT DstAlignedByteOffset, ID3D11UnorderedAccessView *pSrcView) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::ClearRenderTargetView(ID3D11RenderTargetView *pRenderTargetView, const FLOAT ColorRGBA[4]) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::ClearUnorderedAccessViewUint(ID3D11UnorderedAccessView *pUnorderedAccessView, const UINT Values[4]) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::ClearUnorderedAccessViewFloat(ID3D11UnorderedAccessView *pUnorderedAccessView, const FLOAT Values[4]) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::ClearDepthStencilView(ID3D11DepthStencilView *pDepthStencilView, UINT ClearFlags, FLOAT Depth, UINT8 Stencil) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::GenerateMips(ID3D11ShaderResourceView *pShaderResourceView) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::SetResourceMinLOD(ID3D11Resource *pResource, FLOAT MinLOD) {
        // Intentionally a no-op.
}

FLOAT STDMETHODCALLTYPE StubContext::GetResourceMinLOD(ID3D11Resource *pResource) {
        return 0.0f;
}

void STDMETHODCALLTYPE StubContext::ResolveSubresource(ID3D11Resource *pDstResource, UINT DstSubresource, ID3D11Resource *pSrcResource, UINT SrcSubresource, DXGI_FORMAT Format) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::ExecuteCommandList(ID3D11CommandList *pCommandList, WINBOOL RestoreContextState) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::HSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::HSSetShader(ID3D11HullShader *pHullShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::HSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::HSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DSSetShader(ID3D11DomainShader *pDomainShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::DSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::CSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::CSSetUnorderedAccessViews(UINT StartSlot, UINT NumUAVs, ID3D11UnorderedAccessView *const *ppUnorderedAccessViews, const UINT *pUAVInitialCounts) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::CSSetShader(ID3D11ComputeShader *pComputeShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::CSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::CSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::VSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
        ClearPointers(ppConstantBuffers, NumBuffers);
}

void STDMETHODCALLTYPE StubContext::PSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
        ClearPointers(ppShaderResourceViews, NumViews);
}

void STDMETHODCALLTYPE StubContext::PSGetShader(ID3D11PixelShader **ppPixelShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
        if (ppPixelShader != nullptr) *ppPixelShader = nullptr;
        if (ppClassInstances != nullptr) *ppClassInstances = nullptr;
        if (pNumClassInstances != nullptr) *pNumClassInstances = {};
}

void STDMETHODCALLTYPE StubContext::PSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
        ClearPointers(ppSamplers, NumSamplers);
}

void STDMETHODCALLTYPE StubContext::VSGetShader(ID3D11VertexShader **ppVertexShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
        if (ppVertexShader != nullptr) *ppVertexShader = nullptr;
        if (ppClassInstances != nullptr) *ppClassInstances = nullptr;
        if (pNumClassInstances != nullptr) *pNumClassInstances = {};
}

void STDMETHODCALLTYPE StubContext::PSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
        ClearPointers(ppConstantBuffers, NumBuffers);
}

void STDMETHODCALLTYPE StubContext::IAGetInputLayout(ID3D11InputLayout **ppInputLayout) {
        if (ppInputLayout != nullptr) *ppInputLayout = nullptr;
}

void STDMETHODCALLTYPE StubContext::IAGetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppVertexBuffers, UINT *pStrides, UINT *pOffsets) {
        ClearPointers(ppVertexBuffers, NumBuffers);
        ZeroValues(pStrides, NumBuffers);
        ZeroValues(pOffsets, NumBuffers);
}

void STDMETHODCALLTYPE StubContext::IAGetIndexBuffer(ID3D11Buffer **pIndexBuffer, DXGI_FORMAT *Format, UINT *Offset) {
        if (pIndexBuffer != nullptr) *pIndexBuffer = nullptr;
        if (Format != nullptr) *Format = DXGI_FORMAT_UNKNOWN;
        if (Offset != nullptr) *Offset = 0;
}

void STDMETHODCALLTYPE StubContext::GSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
        ClearPointers(ppConstantBuffers, NumBuffers);
}

void STDMETHODCALLTYPE StubContext::GSGetShader(ID3D11GeometryShader **ppGeometryShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
        if (ppGeometryShader != nullptr) *ppGeometryShader = nullptr;
        if (ppClassInstances != nullptr) *ppClassInstances = nullptr;
        if (pNumClassInstances != nullptr) *pNumClassInstances = {};
}

void STDMETHODCALLTYPE StubContext::IAGetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY *pTopology) {
        if (pTopology != nullptr) *pTopology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
}

void STDMETHODCALLTYPE StubContext::VSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
        ClearPointers(ppShaderResourceViews, NumViews);
}

void STDMETHODCALLTYPE StubContext::VSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
        ClearPointers(ppSamplers, NumSamplers);
}

void STDMETHODCALLTYPE StubContext::GetPredication(ID3D11Predicate **ppPredicate, WINBOOL *pPredicateValue) {
        if (ppPredicate != nullptr) *ppPredicate = nullptr;
        if (pPredicateValue != nullptr) *pPredicateValue = {};
}

void STDMETHODCALLTYPE StubContext::GSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
        ClearPointers(ppShaderResourceViews, NumViews);
}

void STDMETHODCALLTYPE StubContext::GSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
        ClearPointers(ppSamplers, NumSamplers);
}

void STDMETHODCALLTYPE StubContext::OMGetRenderTargets(UINT NumViews, ID3D11RenderTargetView **ppRenderTargetViews, ID3D11DepthStencilView **ppDepthStencilView) {
        ClearPointers(ppRenderTargetViews, NumViews);
        if (ppDepthStencilView != nullptr) *ppDepthStencilView = nullptr;
}

void STDMETHODCALLTYPE StubContext::OMGetRenderTargetsAndUnorderedAccessViews(UINT NumRTVs, ID3D11RenderTargetView **ppRenderTargetViews, ID3D11DepthStencilView **ppDepthStencilView, UINT UAVStartSlot, UINT NumUAVs, ID3D11UnorderedAccessView **ppUnorderedAccessViews) {
        ClearPointers(ppRenderTargetViews, NumRTVs);
        if (ppDepthStencilView != nullptr) *ppDepthStencilView = nullptr;
        ClearPointers(ppUnorderedAccessViews, NumUAVs);
}

void STDMETHODCALLTYPE StubContext::OMGetBlendState(ID3D11BlendState **ppBlendState, FLOAT BlendFactor[4], UINT *pSampleMask) {
        if (ppBlendState != nullptr) *ppBlendState = nullptr;
        ZeroValues(BlendFactor, 4);
        if (pSampleMask != nullptr) *pSampleMask = 0;
}

void STDMETHODCALLTYPE StubContext::OMGetDepthStencilState(ID3D11DepthStencilState **ppDepthStencilState, UINT *pStencilRef) {
        if (ppDepthStencilState != nullptr) *ppDepthStencilState = nullptr;
        if (pStencilRef != nullptr) *pStencilRef = {};
}

void STDMETHODCALLTYPE StubContext::SOGetTargets(UINT NumBuffers, ID3D11Buffer **ppSOTargets) {
        ClearPointers(ppSOTargets, NumBuffers);
}

void STDMETHODCALLTYPE StubContext::RSGetState(ID3D11RasterizerState **ppRasterizerState) {
        if (ppRasterizerState != nullptr) *ppRasterizerState = nullptr;
}

void STDMETHODCALLTYPE StubContext::RSGetViewports(UINT *pNumViewports, D3D11_VIEWPORT *pViewports) {
        if (pNumViewports != nullptr) *pNumViewports = {};
}

void STDMETHODCALLTYPE StubContext::RSGetScissorRects(UINT *pNumRects, D3D11_RECT *pRects) {
        if (pNumRects != nullptr) *pNumRects = {};
}

void STDMETHODCALLTYPE StubContext::HSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
        ClearPointers(ppShaderResourceViews, NumViews);
}

void STDMETHODCALLTYPE StubContext::HSGetShader(ID3D11HullShader **ppHullShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
        if (ppHullShader != nullptr) *ppHullShader = nullptr;
        if (ppClassInstances != nullptr) *ppClassInstances = nullptr;
        if (pNumClassInstances != nullptr) *pNumClassInstances = {};
}

void STDMETHODCALLTYPE StubContext::HSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
        ClearPointers(ppSamplers, NumSamplers);
}

void STDMETHODCALLTYPE StubContext::HSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
        ClearPointers(ppConstantBuffers, NumBuffers);
}

void STDMETHODCALLTYPE StubContext::DSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
        ClearPointers(ppShaderResourceViews, NumViews);
}

void STDMETHODCALLTYPE StubContext::DSGetShader(ID3D11DomainShader **ppDomainShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
        if (ppDomainShader != nullptr) *ppDomainShader = nullptr;
        if (ppClassInstances != nullptr) *ppClassInstances = nullptr;
        if (pNumClassInstances != nullptr) *pNumClassInstances = {};
}

void STDMETHODCALLTYPE StubContext::DSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
        ClearPointers(ppSamplers, NumSamplers);
}

void STDMETHODCALLTYPE StubContext::DSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
        ClearPointers(ppConstantBuffers, NumBuffers);
}

void STDMETHODCALLTYPE StubContext::CSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
        ClearPointers(ppShaderResourceViews, NumViews);
}

void STDMETHODCALLTYPE StubContext::CSGetUnorderedAccessViews(UINT StartSlot, UINT NumUAVs, ID3D11UnorderedAccessView **ppUnorderedAccessViews) {
        ClearPointers(ppUnorderedAccessViews, NumUAVs);
}

void STDMETHODCALLTYPE StubContext::CSGetShader(ID3D11ComputeShader **ppComputeShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
        if (ppComputeShader != nullptr) *ppComputeShader = nullptr;
        if (ppClassInstances != nullptr) *ppClassInstances = nullptr;
        if (pNumClassInstances != nullptr) *pNumClassInstances = {};
}

void STDMETHODCALLTYPE StubContext::CSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
        ClearPointers(ppSamplers, NumSamplers);
}

void STDMETHODCALLTYPE StubContext::CSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
        ClearPointers(ppConstantBuffers, NumBuffers);
}

void STDMETHODCALLTYPE StubContext::ClearState() {
        // Intentionally a no-op.
}

void STDMETHODCALLTYPE StubContext::Flush() {
        // Intentionally a no-op.
}

D3D11_DEVICE_CONTEXT_TYPE STDMETHODCALLTYPE StubContext::GetType() {
        return D3D11_DEVICE_CONTEXT_IMMEDIATE;
}

UINT STDMETHODCALLTYPE StubContext::GetContextFlags() {
        return 0;
}

HRESULT STDMETHODCALLTYPE StubContext::FinishCommandList(WINBOOL RestoreDeferredContextState, ID3D11CommandList **ppCommandList) {
        if (ppCommandList != nullptr) *ppCommandList = nullptr;
        return E_FAIL;
}
}  // namespace

HRESULT CreateStubDevice(D3D_FEATURE_LEVEL level, UINT flags,
                         ID3D11Device** device, D3D_FEATURE_LEVEL* obtained_level,
                         ID3D11DeviceContext** immediate_context) {
    if (device != nullptr) *device = nullptr;
    if (immediate_context != nullptr) *immediate_context = nullptr;
    if (obtained_level != nullptr) *obtained_level = level;

    // This is the documented feature-level probe form of D3D11CreateDevice.
    if (device == nullptr && immediate_context == nullptr) return S_FALSE;

    auto* lifetime = new (std::nothrow) StubLifetime;
    if (lifetime == nullptr) {
        if (obtained_level != nullptr) *obtained_level = static_cast<D3D_FEATURE_LEVEL>(0);
        return E_OUTOFMEMORY;
    }
    auto* dev = new (std::nothrow) StubDevice(lifetime, level, flags);
    if (dev == nullptr) {
        delete lifetime;
        if (obtained_level != nullptr) *obtained_level = static_cast<D3D_FEATURE_LEVEL>(0);
        return E_OUTOFMEMORY;
    }
    auto* ctx = new (std::nothrow) StubContext(lifetime);
    if (ctx == nullptr) {
        delete dev;
        delete lifetime;
        if (obtained_level != nullptr) *obtained_level = static_cast<D3D_FEATURE_LEVEL>(0);
        return E_OUTOFMEMORY;
    }
    lifetime->device = dev;
    lifetime->context = ctx;

    // Each requested output owns one reference in the shared lifetime.
    if (device != nullptr) { dev->AddRef(); *device = dev; }
    if (immediate_context != nullptr) { ctx->AddRef(); *immediate_context = ctx; }
    return S_OK;
}
}  // namespace dxfix
