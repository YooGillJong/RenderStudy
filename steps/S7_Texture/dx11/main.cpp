// S7 · 텍스처 매핑 (DX11)
// 새로 배우는 것: 텍스처 업로드, SRV와 Sampler, 원근 보정 보간, sRGB
#include "dx11_app.h"
#include "scene.h"
#include <cstddef>

struct GpuMesh
{
    ComPtr<ID3D11Buffer> vb, ib;
    UINT indexCount = 0;
};

class S7 final : public Dx11App
{
    Scene scene_;
    std::vector<GpuMesh>       meshes_;
    ComPtr<ID3D11Buffer>       cb_;
    ComPtr<ID3D11VertexShader> vs_, vsAffine_;
    ComPtr<ID3D11PixelShader>  ps_, psAffine_;
    ComPtr<ID3D11ShaderResourceView> srv_, srvAsUnorm_;       // [S7]
    ComPtr<ID3D11SamplerState>       wrap_, clamp_;           // [S7]
    ComPtr<ID3D11InputLayout>  layout_;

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
        EnableDepth();
        CreateTexture();

        ComPtr<ID3DBlob> vsCode = Compile(L"S7.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S7.hlsl", "PSMain", "ps_5_0").Get());
        vsAffine_ = MakeVS(Compile(L"S7.hlsl", "VSMain", "vs_5_0", "AFFINE").Get());
        psAffine_ = MakePS(Compile(L"S7.hlsl", "PSMain", "ps_5_0", "AFFINE").Get());
        const D3D11_INPUT_ELEMENT_DESC elements[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, pos), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        Check(device->CreateInputLayout(elements, 2, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &layout_), L"CreateInputLayout");
    }

    void CreateTexture()
    {
        const Image& img = scene_.texture;
        D3D11_TEXTURE2D_DESC t{};
        t.Width = img.width;
        t.Height = img.height;
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;             // 형식은 뷰에서 정한다 (비교 실험을 위해)
        t.SampleDesc = { 1, 0 };
        t.Usage = D3D11_USAGE_IMMUTABLE;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        // SysMemPitch(RowPitch) = 한 줄의 바이트 수. 틀리면 이미지가 비스듬히 밀린다
        const D3D11_SUBRESOURCE_DATA init{ img.rgba.data(), UINT(img.width * 4), 0 };
        ComPtr<ID3D11Texture2D> texture;
        Check(device->CreateTexture2D(&t, &init, &texture), L"텍스처 생성");

        // _SRGB 뷰: 읽을 때 감마를 풀어 선형 값으로 준다. 이미지 파일의 색에는 이쪽이 맞다
        D3D11_SHADER_RESOURCE_VIEW_DESC v{};
        v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        v.Texture2D.MipLevels = 1;
        v.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        Check(device->CreateShaderResourceView(texture.Get(), &v, &srv_), L"SRV 생성");
        v.Format = DXGI_FORMAT_R8G8B8A8_UNORM;                // [실험 G] 감마를 풀지 않는 잘못된 뷰
        Check(device->CreateShaderResourceView(texture.Get(), &v, &srvAsUnorm_), L"SRV 생성");

        D3D11_SAMPLER_DESC s{};
        s.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;            // 가장 가까운 텍셀 하나 (S8에서 확장)
        s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        s.MaxLOD = D3D11_FLOAT32_MAX;
        Check(device->CreateSamplerState(&s, &wrap_), L"샘플러 생성");
        s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        Check(device->CreateSamplerState(&s, &clamp_), L"샘플러 생성");
    }

    void Draw(const FrameInput& in) override
    {
        const float background[4] = { 0.01f, 0.01f, 0.02f, 1 };          // 이제 선형 값이다
        BeginBackBuffer(background, true);                    // sRGB 뷰에 쓴다: 저장할 때 감마를 다시 입힌다

        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        const bool affine = in.On('P');                       // [실험 P]
        context->VSSetShader(affine ? vsAffine_.Get() : vs_.Get(), nullptr, 0);
        context->VSSetConstantBuffers(0, 1, cb_.GetAddressOf());
        context->PSSetShader(affine ? psAffine_.Get() : ps_.Get(), nullptr, 0);
        // [S7] t0 = 텍스처, s0 = 샘플러
        ID3D11ShaderResourceView* srv = in.On('G') ? srvAsUnorm_.Get() : srv_.Get();   // [실험 G]
        ID3D11SamplerState* sampler = in.On('K') ? clamp_.Get() : wrap_.Get();         // [실험 K]
        context->PSSetShaderResources(0, 1, &srv);
        context->PSSetSamplers(0, 1, &sampler);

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
    S7 app;
    return RunApp(instance, L"S7 DX11", L"" STUDY_KEYS, app);
}
