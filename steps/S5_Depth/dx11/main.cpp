// S5 · 깊이 버퍼 (DX11)
// 새로 배우는 것: 깊이 텍스처 + DSV, DepthStencilState. 셰이더는 S5와 같다
#include "dx11_app.h"
#include "scene.h"
#include <cstddef>

struct GpuMesh
{
    ComPtr<ID3D11Buffer> vb, ib;
    UINT indexCount = 0;
};

class S5 final : public Dx11App
{
    Scene scene_;
    std::vector<GpuMesh>       meshes_;
    ComPtr<ID3D11Buffer>       cb_;
    ComPtr<ID3D11VertexShader> vs_;
    ComPtr<ID3D11PixelShader>  ps_;
    ComPtr<ID3D11InputLayout>  layout_;
    ComPtr<ID3D11DepthStencilView>  depthView_;               // [S5]
    ComPtr<ID3D11DepthStencilState> depthOn_, depthOff_;      // [S5]

    // [S5] 백버퍼와 크기가 같은 깊이 텍스처. 창 크기가 바뀌면 다시 만든다
    void CreateDepthTexture()
    {
        D3D11_TEXTURE2D_DESC t{};
        t.Width = width;
        t.Height = height;
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_D32_FLOAT;                     // 픽셀마다 32비트 실수 깊이
        t.SampleDesc = { 1, 0 };
        t.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        ComPtr<ID3D11Texture2D> texture;
        Check(device->CreateTexture2D(&t, nullptr, &texture), L"깊이 텍스처 생성");
        Check(device->CreateDepthStencilView(texture.Get(), nullptr, depthView_.ReleaseAndGetAddressOf()), L"DSV 생성");
    }
    void OnResize() override { CreateDepthTexture(); }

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

        // [S5] 깊이 테스트 규칙
        CreateDepthTexture();
        D3D11_DEPTH_STENCIL_DESC ds{};
        ds.DepthEnable = TRUE;
        ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;       // 통과하면 깊이도 갱신
        ds.DepthFunc = D3D11_COMPARISON_LESS;                 // 더 가까울 때만 통과
        Check(device->CreateDepthStencilState(&ds, &depthOn_), L"DepthStencilState 생성");
        ds.DepthEnable = FALSE;
        Check(device->CreateDepthStencilState(&ds, &depthOff_), L"DepthStencilState 생성");

        ComPtr<ID3DBlob> vsCode = Compile(L"S5.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S5.hlsl", "PSMain", "ps_5_0").Get());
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

        // [S5] 매 프레임 "가장 멀다(1.0)"로 지우고, 색 버퍼와 함께 묶는다
        context->ClearDepthStencilView(depthView_.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
        context->OMSetRenderTargets(1, rtv.GetAddressOf(), depthView_.Get());
        context->OMSetDepthStencilState(in.On('Z') ? depthOff_.Get() : depthOn_.Get(), 0);   // [실험 Z]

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
    S5 app;
    return RunApp(instance, L"S5 DX11", L"" STUDY_KEYS, app);
}
