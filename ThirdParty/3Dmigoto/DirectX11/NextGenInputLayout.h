#pragma once
#include <d3d11.h>
#include "NextGenInstanceFormat.h"

namespace NextGenInputLayout {
// Classification follows the D3D object's lifetime; recycled interface addresses
// cannot inherit an earlier layout's contract. Read once when the game binds it.
static const GUID key = {0x52a89257,0x7c39,0x42d3,{0xa2,0x6f,0xe4,0xd7,0x61,0x49,0x32,0x81}};
inline void Record(ID3D11InputLayout *layout, const D3D11_INPUT_ELEMENT_DESC *elements, UINT count)
{
    const UINT kind = unsigned(NextGenInstanceFormat::Classify(elements, count));
    if (layout && kind) layout->SetPrivateData(key, sizeof(kind), &kind);
}
inline NextGenInstanceFormat::Kind Read(ID3D11InputLayout *layout)
{
    UINT kind = 0, bytes = sizeof(kind);
    if (!layout || FAILED(layout->GetPrivateData(key, &bytes, &kind)) || bytes != sizeof(kind)
        || kind > unsigned(NextGenInstanceFormat::Kind::UintMetadata))
        return NextGenInstanceFormat::Kind::None;
    return NextGenInstanceFormat::Kind(kind);
}
}
