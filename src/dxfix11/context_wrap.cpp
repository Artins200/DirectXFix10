#include "context_wrap.h"

namespace {
constexpr GUID kIID_IUnknown = {0x00000000, 0x0000, 0x0000, {0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
constexpr GUID kIID_ID3D11DeviceChild = {0x1841e5c8, 0x16b0, 0x489b, {0xBC,0xC8,0x44,0xCF,0xB0,0xD5,0xDE,0xAE}};
constexpr GUID kIID_ID3D11DeviceContext = {0xc0bfa96c, 0xe089, 0x44fb, {0x8E,0xAF,0x26,0xF8,0x79,0x61,0x90,0xDA}};
}  // namespace

namespace dxfix {

ContextWrapper::ContextWrapper(ID3D11DeviceContext* real, ID3D11Device* device)
    : real_(real), device_(device) {
    if (device_ != nullptr) device_->AddRef();
}
ContextWrapper::~ContextWrapper() {
    if (real_ != nullptr) real_->Release();
    if (device_ != nullptr) device_->Release();
}
HRESULT STDMETHODCALLTYPE ContextWrapper::QueryInterface(REFIID riid, void** ppv) {
    if (ppv == nullptr) return E_POINTER;
    *ppv = nullptr;
    if (IsEqualGUID(riid, kIID_IUnknown) ||
        IsEqualGUID(riid, kIID_ID3D11DeviceContext) ||
        IsEqualGUID(riid, kIID_ID3D11DeviceChild)) {
        *ppv = static_cast<ID3D11DeviceContext*>(this);
        AddRef();
        return S_OK;
    }
    // Forwarding an unsupported derived interface would return the real
    // context and let callers bypass the device wrapper through GetDevice().
    return E_NOINTERFACE;
}
ULONG STDMETHODCALLTYPE ContextWrapper::AddRef() { return ++refs_; }
ULONG STDMETHODCALLTYPE ContextWrapper::Release() {
    const ULONG remaining = --refs_;
    if (remaining == 0) delete this;
    return remaining;
}
void STDMETHODCALLTYPE ContextWrapper::GetDevice(ID3D11Device** ppDevice) {
    if (ppDevice == nullptr) return;
    *ppDevice = nullptr;
    if (device_ != nullptr) {
        *ppDevice = device_;
        device_->AddRef();
    }
}

HRESULT STDMETHODCALLTYPE ContextWrapper::GetPrivateData(REFGUID guid, UINT *pDataSize, void *pData) {
    return real_->GetPrivateData(guid, pDataSize, pData);
}

HRESULT STDMETHODCALLTYPE ContextWrapper::SetPrivateData(REFGUID guid, UINT DataSize, const void *pData) {
    return real_->SetPrivateData(guid, DataSize, pData);
}

HRESULT STDMETHODCALLTYPE ContextWrapper::SetPrivateDataInterface(REFGUID guid, const IUnknown *pData) {
    return real_->SetPrivateDataInterface(guid, pData);
}

void STDMETHODCALLTYPE ContextWrapper::VSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
    real_->VSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::PSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
    real_->PSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::PSSetShader(ID3D11PixelShader *pPixelShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
    real_->PSSetShader(pPixelShader, ppClassInstances, NumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::PSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
    real_->PSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::VSSetShader(ID3D11VertexShader *pVertexShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
    real_->VSSetShader(pVertexShader, ppClassInstances, NumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation) {
    real_->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
}

void STDMETHODCALLTYPE ContextWrapper::Draw(UINT VertexCount, UINT StartVertexLocation) {
    real_->Draw(VertexCount, StartVertexLocation);
}

HRESULT STDMETHODCALLTYPE ContextWrapper::Map(ID3D11Resource *pResource, UINT Subresource, D3D11_MAP MapType, UINT MapFlags, D3D11_MAPPED_SUBRESOURCE *pMappedResource) {
    return real_->Map(pResource, Subresource, MapType, MapFlags, pMappedResource);
}

void STDMETHODCALLTYPE ContextWrapper::Unmap(ID3D11Resource *pResource, UINT Subresource) {
    real_->Unmap(pResource, Subresource);
}

void STDMETHODCALLTYPE ContextWrapper::PSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
    real_->PSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::IASetInputLayout(ID3D11InputLayout *pInputLayout) {
    real_->IASetInputLayout(pInputLayout);
}

void STDMETHODCALLTYPE ContextWrapper::IASetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppVertexBuffers, const UINT *pStrides, const UINT *pOffsets) {
    real_->IASetVertexBuffers(StartSlot, NumBuffers, ppVertexBuffers, pStrides, pOffsets);
}

void STDMETHODCALLTYPE ContextWrapper::IASetIndexBuffer(ID3D11Buffer *pIndexBuffer, DXGI_FORMAT Format, UINT Offset) {
    real_->IASetIndexBuffer(pIndexBuffer, Format, Offset);
}

void STDMETHODCALLTYPE ContextWrapper::DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation) {
    real_->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation, BaseVertexLocation, StartInstanceLocation);
}

void STDMETHODCALLTYPE ContextWrapper::DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation) {
    real_->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
}

void STDMETHODCALLTYPE ContextWrapper::GSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
    real_->GSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::GSSetShader(ID3D11GeometryShader *pShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
    real_->GSSetShader(pShader, ppClassInstances, NumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY Topology) {
    real_->IASetPrimitiveTopology(Topology);
}

void STDMETHODCALLTYPE ContextWrapper::VSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
    real_->VSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::VSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
    real_->VSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::Begin(ID3D11Asynchronous *pAsync) {
    real_->Begin(pAsync);
}

void STDMETHODCALLTYPE ContextWrapper::End(ID3D11Asynchronous *pAsync) {
    real_->End(pAsync);
}

HRESULT STDMETHODCALLTYPE ContextWrapper::GetData(ID3D11Asynchronous *pAsync, void *pData, UINT DataSize, UINT GetDataFlags) {
    return real_->GetData(pAsync, pData, DataSize, GetDataFlags);
}

void STDMETHODCALLTYPE ContextWrapper::SetPredication(ID3D11Predicate *pPredicate, WINBOOL PredicateValue) {
    real_->SetPredication(pPredicate, PredicateValue);
}

void STDMETHODCALLTYPE ContextWrapper::GSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
    real_->GSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::GSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
    real_->GSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::OMSetRenderTargets(UINT NumViews, ID3D11RenderTargetView *const *ppRenderTargetViews, ID3D11DepthStencilView *pDepthStencilView) {
    real_->OMSetRenderTargets(NumViews, ppRenderTargetViews, pDepthStencilView);
}

void STDMETHODCALLTYPE ContextWrapper::OMSetRenderTargetsAndUnorderedAccessViews(UINT NumRTVs, ID3D11RenderTargetView *const *ppRenderTargetViews, ID3D11DepthStencilView *pDepthStencilView, UINT UAVStartSlot, UINT NumUAVs, ID3D11UnorderedAccessView *const *ppUnorderedAccessViews, const UINT *pUAVInitialCounts) {
    real_->OMSetRenderTargetsAndUnorderedAccessViews(NumRTVs, ppRenderTargetViews, pDepthStencilView, UAVStartSlot, NumUAVs, ppUnorderedAccessViews, pUAVInitialCounts);
}

void STDMETHODCALLTYPE ContextWrapper::OMSetBlendState(ID3D11BlendState *pBlendState, const FLOAT BlendFactor[4], UINT SampleMask) {
    real_->OMSetBlendState(pBlendState, BlendFactor, SampleMask);
}

void STDMETHODCALLTYPE ContextWrapper::OMSetDepthStencilState(ID3D11DepthStencilState *pDepthStencilState, UINT StencilRef) {
    real_->OMSetDepthStencilState(pDepthStencilState, StencilRef);
}

void STDMETHODCALLTYPE ContextWrapper::SOSetTargets(UINT NumBuffers, ID3D11Buffer *const *ppSOTargets, const UINT *pOffsets) {
    real_->SOSetTargets(NumBuffers, ppSOTargets, pOffsets);
}

void STDMETHODCALLTYPE ContextWrapper::DrawAuto() {
    real_->DrawAuto();
}

void STDMETHODCALLTYPE ContextWrapper::DrawIndexedInstancedIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) {
    real_->DrawIndexedInstancedIndirect(pBufferForArgs, AlignedByteOffsetForArgs);
}

void STDMETHODCALLTYPE ContextWrapper::DrawInstancedIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) {
    real_->DrawInstancedIndirect(pBufferForArgs, AlignedByteOffsetForArgs);
}

void STDMETHODCALLTYPE ContextWrapper::Dispatch(UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ) {
    real_->Dispatch(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
}

void STDMETHODCALLTYPE ContextWrapper::DispatchIndirect(ID3D11Buffer *pBufferForArgs, UINT AlignedByteOffsetForArgs) {
    real_->DispatchIndirect(pBufferForArgs, AlignedByteOffsetForArgs);
}

void STDMETHODCALLTYPE ContextWrapper::RSSetState(ID3D11RasterizerState *pRasterizerState) {
    real_->RSSetState(pRasterizerState);
}

void STDMETHODCALLTYPE ContextWrapper::RSSetViewports(UINT NumViewports, const D3D11_VIEWPORT *pViewports) {
    real_->RSSetViewports(NumViewports, pViewports);
}

void STDMETHODCALLTYPE ContextWrapper::RSSetScissorRects(UINT NumRects, const D3D11_RECT *pRects) {
    real_->RSSetScissorRects(NumRects, pRects);
}

void STDMETHODCALLTYPE ContextWrapper::CopySubresourceRegion(ID3D11Resource *pDstResource, UINT DstSubresource, UINT DstX, UINT DstY, UINT DstZ, ID3D11Resource *pSrcResource, UINT SrcSubresource, const D3D11_BOX *pSrcBox) {
    real_->CopySubresourceRegion(pDstResource, DstSubresource, DstX, DstY, DstZ, pSrcResource, SrcSubresource, pSrcBox);
}

void STDMETHODCALLTYPE ContextWrapper::CopyResource(ID3D11Resource *pDstResource, ID3D11Resource *pSrcResource) {
    real_->CopyResource(pDstResource, pSrcResource);
}

void STDMETHODCALLTYPE ContextWrapper::UpdateSubresource(ID3D11Resource *pDstResource, UINT DstSubresource, const D3D11_BOX *pDstBox, const void *pSrcData, UINT SrcRowPitch, UINT SrcDepthPitch) {
    real_->UpdateSubresource(pDstResource, DstSubresource, pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch);
}

void STDMETHODCALLTYPE ContextWrapper::CopyStructureCount(ID3D11Buffer *pDstBuffer, UINT DstAlignedByteOffset, ID3D11UnorderedAccessView *pSrcView) {
    real_->CopyStructureCount(pDstBuffer, DstAlignedByteOffset, pSrcView);
}

void STDMETHODCALLTYPE ContextWrapper::ClearRenderTargetView(ID3D11RenderTargetView *pRenderTargetView, const FLOAT ColorRGBA[4]) {
    real_->ClearRenderTargetView(pRenderTargetView, ColorRGBA);
}

void STDMETHODCALLTYPE ContextWrapper::ClearUnorderedAccessViewUint(ID3D11UnorderedAccessView *pUnorderedAccessView, const UINT Values[4]) {
    real_->ClearUnorderedAccessViewUint(pUnorderedAccessView, Values);
}

void STDMETHODCALLTYPE ContextWrapper::ClearUnorderedAccessViewFloat(ID3D11UnorderedAccessView *pUnorderedAccessView, const FLOAT Values[4]) {
    real_->ClearUnorderedAccessViewFloat(pUnorderedAccessView, Values);
}

void STDMETHODCALLTYPE ContextWrapper::ClearDepthStencilView(ID3D11DepthStencilView *pDepthStencilView, UINT ClearFlags, FLOAT Depth, UINT8 Stencil) {
    real_->ClearDepthStencilView(pDepthStencilView, ClearFlags, Depth, Stencil);
}

void STDMETHODCALLTYPE ContextWrapper::GenerateMips(ID3D11ShaderResourceView *pShaderResourceView) {
    real_->GenerateMips(pShaderResourceView);
}

void STDMETHODCALLTYPE ContextWrapper::SetResourceMinLOD(ID3D11Resource *pResource, FLOAT MinLOD) {
    real_->SetResourceMinLOD(pResource, MinLOD);
}

FLOAT STDMETHODCALLTYPE ContextWrapper::GetResourceMinLOD(ID3D11Resource *pResource) {
    return real_->GetResourceMinLOD(pResource);
}

void STDMETHODCALLTYPE ContextWrapper::ResolveSubresource(ID3D11Resource *pDstResource, UINT DstSubresource, ID3D11Resource *pSrcResource, UINT SrcSubresource, DXGI_FORMAT Format) {
    real_->ResolveSubresource(pDstResource, DstSubresource, pSrcResource, SrcSubresource, Format);
}

void STDMETHODCALLTYPE ContextWrapper::ExecuteCommandList(ID3D11CommandList *pCommandList, WINBOOL RestoreContextState) {
    real_->ExecuteCommandList(pCommandList, RestoreContextState);
}

void STDMETHODCALLTYPE ContextWrapper::HSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
    real_->HSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::HSSetShader(ID3D11HullShader *pHullShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
    real_->HSSetShader(pHullShader, ppClassInstances, NumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::HSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
    real_->HSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::HSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
    real_->HSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::DSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
    real_->DSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::DSSetShader(ID3D11DomainShader *pDomainShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
    real_->DSSetShader(pDomainShader, ppClassInstances, NumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::DSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
    real_->DSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::DSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
    real_->DSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::CSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView *const *ppShaderResourceViews) {
    real_->CSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::CSSetUnorderedAccessViews(UINT StartSlot, UINT NumUAVs, ID3D11UnorderedAccessView *const *ppUnorderedAccessViews, const UINT *pUAVInitialCounts) {
    real_->CSSetUnorderedAccessViews(StartSlot, NumUAVs, ppUnorderedAccessViews, pUAVInitialCounts);
}

void STDMETHODCALLTYPE ContextWrapper::CSSetShader(ID3D11ComputeShader *pComputeShader, ID3D11ClassInstance *const *ppClassInstances, UINT NumClassInstances) {
    real_->CSSetShader(pComputeShader, ppClassInstances, NumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::CSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState *const *ppSamplers) {
    real_->CSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::CSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer *const *ppConstantBuffers) {
    real_->CSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::VSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
    real_->VSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::PSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
    real_->PSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::PSGetShader(ID3D11PixelShader **ppPixelShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
    real_->PSGetShader(ppPixelShader, ppClassInstances, pNumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::PSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
    real_->PSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::VSGetShader(ID3D11VertexShader **ppVertexShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
    real_->VSGetShader(ppVertexShader, ppClassInstances, pNumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::PSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
    real_->PSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::IAGetInputLayout(ID3D11InputLayout **ppInputLayout) {
    real_->IAGetInputLayout(ppInputLayout);
}

void STDMETHODCALLTYPE ContextWrapper::IAGetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppVertexBuffers, UINT *pStrides, UINT *pOffsets) {
    real_->IAGetVertexBuffers(StartSlot, NumBuffers, ppVertexBuffers, pStrides, pOffsets);
}

void STDMETHODCALLTYPE ContextWrapper::IAGetIndexBuffer(ID3D11Buffer **pIndexBuffer, DXGI_FORMAT *Format, UINT *Offset) {
    real_->IAGetIndexBuffer(pIndexBuffer, Format, Offset);
}

void STDMETHODCALLTYPE ContextWrapper::GSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
    real_->GSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::GSGetShader(ID3D11GeometryShader **ppGeometryShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
    real_->GSGetShader(ppGeometryShader, ppClassInstances, pNumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::IAGetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY *pTopology) {
    real_->IAGetPrimitiveTopology(pTopology);
}

void STDMETHODCALLTYPE ContextWrapper::VSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
    real_->VSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::VSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
    real_->VSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::GetPredication(ID3D11Predicate **ppPredicate, WINBOOL *pPredicateValue) {
    real_->GetPredication(ppPredicate, pPredicateValue);
}

void STDMETHODCALLTYPE ContextWrapper::GSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
    real_->GSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::GSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
    real_->GSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::OMGetRenderTargets(UINT NumViews, ID3D11RenderTargetView **ppRenderTargetViews, ID3D11DepthStencilView **ppDepthStencilView) {
    real_->OMGetRenderTargets(NumViews, ppRenderTargetViews, ppDepthStencilView);
}

void STDMETHODCALLTYPE ContextWrapper::OMGetRenderTargetsAndUnorderedAccessViews(UINT NumRTVs, ID3D11RenderTargetView **ppRenderTargetViews, ID3D11DepthStencilView **ppDepthStencilView, UINT UAVStartSlot, UINT NumUAVs, ID3D11UnorderedAccessView **ppUnorderedAccessViews) {
    real_->OMGetRenderTargetsAndUnorderedAccessViews(NumRTVs, ppRenderTargetViews, ppDepthStencilView, UAVStartSlot, NumUAVs, ppUnorderedAccessViews);
}

void STDMETHODCALLTYPE ContextWrapper::OMGetBlendState(ID3D11BlendState **ppBlendState, FLOAT BlendFactor[4], UINT *pSampleMask) {
    real_->OMGetBlendState(ppBlendState, BlendFactor, pSampleMask);
}

void STDMETHODCALLTYPE ContextWrapper::OMGetDepthStencilState(ID3D11DepthStencilState **ppDepthStencilState, UINT *pStencilRef) {
    real_->OMGetDepthStencilState(ppDepthStencilState, pStencilRef);
}

void STDMETHODCALLTYPE ContextWrapper::SOGetTargets(UINT NumBuffers, ID3D11Buffer **ppSOTargets) {
    real_->SOGetTargets(NumBuffers, ppSOTargets);
}

void STDMETHODCALLTYPE ContextWrapper::RSGetState(ID3D11RasterizerState **ppRasterizerState) {
    real_->RSGetState(ppRasterizerState);
}

void STDMETHODCALLTYPE ContextWrapper::RSGetViewports(UINT *pNumViewports, D3D11_VIEWPORT *pViewports) {
    real_->RSGetViewports(pNumViewports, pViewports);
}

void STDMETHODCALLTYPE ContextWrapper::RSGetScissorRects(UINT *pNumRects, D3D11_RECT *pRects) {
    real_->RSGetScissorRects(pNumRects, pRects);
}

void STDMETHODCALLTYPE ContextWrapper::HSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
    real_->HSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::HSGetShader(ID3D11HullShader **ppHullShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
    real_->HSGetShader(ppHullShader, ppClassInstances, pNumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::HSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
    real_->HSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::HSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
    real_->HSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::DSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
    real_->DSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::DSGetShader(ID3D11DomainShader **ppDomainShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
    real_->DSGetShader(ppDomainShader, ppClassInstances, pNumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::DSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
    real_->DSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::DSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
    real_->DSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::CSGetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView **ppShaderResourceViews) {
    real_->CSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

void STDMETHODCALLTYPE ContextWrapper::CSGetUnorderedAccessViews(UINT StartSlot, UINT NumUAVs, ID3D11UnorderedAccessView **ppUnorderedAccessViews) {
    real_->CSGetUnorderedAccessViews(StartSlot, NumUAVs, ppUnorderedAccessViews);
}

void STDMETHODCALLTYPE ContextWrapper::CSGetShader(ID3D11ComputeShader **ppComputeShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances) {
    real_->CSGetShader(ppComputeShader, ppClassInstances, pNumClassInstances);
}

void STDMETHODCALLTYPE ContextWrapper::CSGetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState **ppSamplers) {
    real_->CSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

void STDMETHODCALLTYPE ContextWrapper::CSGetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer **ppConstantBuffers) {
    real_->CSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

void STDMETHODCALLTYPE ContextWrapper::ClearState() {
    real_->ClearState();
}

void STDMETHODCALLTYPE ContextWrapper::Flush() {
    real_->Flush();
}

D3D11_DEVICE_CONTEXT_TYPE STDMETHODCALLTYPE ContextWrapper::GetType() {
    return real_->GetType();
}

UINT STDMETHODCALLTYPE ContextWrapper::GetContextFlags() {
    return real_->GetContextFlags();
}

HRESULT STDMETHODCALLTYPE ContextWrapper::FinishCommandList(WINBOOL RestoreDeferredContextState, ID3D11CommandList **ppCommandList) {
    return real_->FinishCommandList(RestoreDeferredContextState, ppCommandList);
}
}  // namespace dxfix
