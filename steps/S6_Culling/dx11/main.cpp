// S6 · 컬링과 와이어프레임 (DX11)
// 새로 배우는 것: Rasterizer State. 필요한 조합을 미리 만들어 두고 바꿔 끼운다
#include "dx11_app.h"
#include "scene.h"
#include <cstddef>

struct GpuMesh
{
    ComPtr<ID3D11Buffer> vb, ib;
    UINT indexCount = 0;
};

class S6 final : public Dx11App
{
    Scene scene_;
    std::vector<GpuMesh>       meshes_;
    ComPtr<ID3D11Buffer>       cb_;
    ComPtr<ID3D11VertexShader> vs_;
    ComPtr<ID3D11PixelShader>  ps_;
    ComPtr<ID3D11InputLayout>  layout_;
    ComPtr<ID3D11RasterizerState> cullBack_, cullNone_, wireframe_, frontCCW_;   // [S6]

    void Load() override
    {
        for (const MeshData& m : scene_.meshes)
        {
            GpuMesh g;
            g.vb = MakeBuffer(m.vertices.data(), m.vertices.size() * sizeof(Vertex), D3D11_BIND_VERTEX_BUFFER);
            g.ib = MakeBuffer(m.indices.data(), m.indices.size() * sizeof(uint32_t), D3D11_BIND_INDEX_BUFFER);   // 
            g.indexCount = UINT(m.indices.size());
            meshes_.push_back(g);
        }
        cb_ = MakeConstantBuffer(sizeof(Mat4));
        EnableDepth();                                        // S5에서 만든 깊이 버퍼

        // [S6] 래스터라이저 설정은 객체 하나로 묶여 있다. 만드는 비용이 커서 초기화 때 한 번만 만든다
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_SOLID;
        r.CullMode = D3D11_CULL_BACK;
        r.FrontCounterClockwise = FALSE;                      // 화면에서 시계 방향 = 앞면
        r.DepthClipEnable = TRUE;
        Check(device->CreateRasterizerState(&r, &cullBack_), L"CreateRasterizerState");
        r.FrontCounterClockwise = TRUE;                       // 거울 변환된 물체용
        Check(device->CreateRasterizerState(&r, &frontCCW_), L"CreateRasterizerState");
        r.CullMode = D3D11_CULL_NONE;
        Check(device->CreateRasterizerState(&r, &cullNone_), L"CreateRasterizerState");
        r.FillMode = D3D11_FILL_WIREFRAME;
        Check(device->CreateRasterizerState(&r, &wireframe_), L"CreateRasterizerState");

        ComPtr<ID3DBlob> vsCode = Compile(L"S6.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S6.hlsl", "PSMain", "ps_5_0").Get());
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

            ID3D11RasterizerState* state = cullBack_.Get();
            if (item.mirrored && in.On('B')) state = frontCCW_.Get();   // [실험 B] 감김 반전 보정
            if (in.On('C')) state = cullNone_.Get();                    // [실험 C]
            if (in.On('F')) state = wireframe_.Get();                   // [실험 F]
            context->RSSetState(state);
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
    S6 app;
    return RunApp(instance, L"S6 DX11", L"" STUDY_KEYS, app);
}
