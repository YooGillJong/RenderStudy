// S4 · 3D 큐브, 카메라, 원근 (DX11)
// 새로 배우는 것: 인덱스 버퍼와 DrawIndexed, World x View x Projection
#include "dx11_app.h"
#include "scene.h"
#include <cstddef>

struct GpuMesh
{
    ComPtr<ID3D11Buffer> vb, ib;
    UINT indexCount = 0;
};

class S4 final : public Dx11App
{
    Scene scene_;
    std::vector<GpuMesh>       meshes_;
    ComPtr<ID3D11Buffer>       cb_;
    ComPtr<ID3D11VertexShader> vs_;
    ComPtr<ID3D11PixelShader>  ps_;
    ComPtr<ID3D11InputLayout>  layout_;

    void Load() override
    {
        for (const MeshData& m : scene_.meshes)
        {
            GpuMesh g;
            g.vb = MakeBuffer(m.vertices.data(), m.vertices.size() * sizeof(Vertex), D3D11_BIND_VERTEX_BUFFER);
            g.ib = MakeBuffer(m.indices.data(), m.indices.size() * sizeof(uint32_t), D3D11_BIND_INDEX_BUFFER);   // [S4]
            g.indexCount = UINT(m.indices.size());
            meshes_.push_back(g);
        }
        cb_ = MakeConstantBuffer(sizeof(Mat4));

        ComPtr<ID3DBlob> vsCode = Compile(L"S4.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S4.hlsl", "PSMain", "ps_5_0").Get());
        const D3D11_INPUT_ELEMENT_DESC elements[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, pos), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, color), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        Check(device->CreateInputLayout(elements, 2, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &layout_), L"CreateInputLayout");
    }

    void Draw(const FrameInput& in) override
    {
        const float background[4] = { 0.10f, 0.10f, 0.15f, 1 };
        BeginBackBuffer(background);

        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(vs_.Get(), nullptr, 0);
        context->VSSetConstantBuffers(0, 1, cb_.GetAddressOf());
        context->PSSetShader(ps_.Get(), nullptr, 0);

        // 물체마다: 행렬 갱신 → 버퍼 바인딩 → Draw
        for (const DrawItem& item : scene_.Update(in))
        {
            const GpuMesh& mesh = meshes_[item.mesh];
            UpdateBuffer(cb_.Get(), &item.transform, sizeof(Mat4));
            const UINT stride = sizeof(Vertex), offset = 0;
            context->IASetVertexBuffers(0, 1, mesh.vb.GetAddressOf(), &stride, &offset);
            context->IASetIndexBuffer(mesh.ib.Get(), DXGI_FORMAT_R32_UINT, 0);
            context->DrawIndexed(mesh.indexCount, 0, 0);
        }
    }
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    S4 app;
    return RunApp(instance, L"S4 DX11", L"" STUDY_KEYS, app);
}
