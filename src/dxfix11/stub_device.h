// Non-rendering fallback used only when no genuine system d3d11.dll exists.
// It lets detection code query a device/context; object creation fails with
// E_FAIL rather than pretending that rendering resources exist.
#pragma once
#include <d3d11.h>
namespace dxfix {
HRESULT CreateStubDevice(D3D_FEATURE_LEVEL level, UINT flags,
                         ID3D11Device** device, D3D_FEATURE_LEVEL* obtained_level,
                         ID3D11DeviceContext** immediate_context);
}
