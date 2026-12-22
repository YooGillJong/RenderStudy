#pragma once
#include <cstddef>
#include "dx11_app.h"
#include "mesh.h"

// MeshData를 GPU 버퍼로 올린 것 (S4에서 한 일)
struct GpuMesh
{
    ComPtr<ID3D11Buffer> vb, ib;
    std::vector<SubMesh> parts;

    void Bind(ID3D11DeviceContext* context) const
    {
        const UINT stride = sizeof(Vertex), offset = 0;
        context->IASetVertexBuffers(0, 1, vb.GetAddressOf(), &stride, &offset);
        context->IASetIndexBuffer(ib.Get(), DXGI_FORMAT_R32_UINT, 0);
    }
};

class MeshApp : public Dx11App      // 위치 + 법선 + UV 정점을 쓰는 단계들의 공통 부분
{
protected:
    GpuMesh Upload(const MeshData& m)
    {
        return { MakeBuffer(m.vertices.data(), m.vertices.size() * sizeof(Vertex), D3D11_BIND_VERTEX_BUFFER),
                 MakeBuffer(m.indices.data(), m.indices.size() * sizeof(uint32_t), D3D11_BIND_INDEX_BUFFER), m.parts };
    }
    ComPtr<ID3D11InputLayout> MakeMeshLayout(ID3DBlob* vsCode)
    {
        const D3D11_INPUT_ELEMENT_DESC e[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, pos), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, normal), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        ComPtr<ID3D11InputLayout> layout;
        Check(device->CreateInputLayout(e, 3, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &layout), L"CreateInputLayout");
        return layout;
    }
};
