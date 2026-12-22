// S8 · 텍셀 필터링과 밉맵 (DX11)
// 새로 배우는 것: 밉 레벨을 가진 텍스처 업로드, 필터가 다른 샘플러 4개
#include "dx11_app.h"
#include "scene.h"
#include <cstddef>

class S8 final : public Dx11App
{
    Scene scene_;
    ComPtr<ID3D11Buffer>             vb_, ib_, cb_;
    ComPtr<ID3D11VertexShader>       vs_;
    ComPtr<ID3D11PixelShader>        ps_;
    ComPtr<ID3D11InputLayout>        layout_;
    ComPtr<ID3D11ShaderResourceView> texture_, tinted_;
    ComPtr<ID3D11SamplerState>       samplers_[5];      // 1~4번 키

    // [S8] 레벨마다 픽셀 데이터를 하나씩 넘긴다. (GPU에게 맡기려면 GenerateMips를 쓴다)
    ComPtr<ID3D11ShaderResourceView> CreateTexture(const std::vector<Image>& mips)
    {
        std::vector<D3D11_SUBRESOURCE_DATA> init;
        for (const Image& m : mips) init.push_back({ m.rgba.data(), UINT(m.width * 4), 0 });
        D3D11_TEXTURE2D_DESC t{};
        t.Width = mips[0].width;
        t.Height = mips[0].height;
        t.MipLevels = UINT(mips.size());                  // 64 → 32 → ... → 1: 7단계
        t.ArraySize = 1;
        t.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        t.SampleDesc = { 1, 0 };
        t.Usage = D3D11_USAGE_IMMUTABLE;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        ComPtr<ID3D11Texture2D> texture;
        Check(device->CreateTexture2D(&t, init.data(), &texture), L"텍스처 생성");
        ComPtr<ID3D11ShaderResourceView> srv;
        Check(device->CreateShaderResourceView(texture.Get(), nullptr, &srv), L"SRV 생성");
        return srv;
    }
    ComPtr<ID3D11SamplerState> CreateSampler(D3D11_FILTER filter, float maxLod)
    {
        D3D11_SAMPLER_DESC s{};
        s.Filter = filter;
        s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        s.MaxAnisotropy = 8;                               // ANISOTROPIC에서만 의미가 있다
        s.MaxLOD = maxLod;                                 // 0이면 밉맵이 있어도 원본만 읽는다
        ComPtr<ID3D11SamplerState> sampler;
        Check(device->CreateSamplerState(&s, &sampler), L"샘플러 생성");
        return sampler;
    }

    void Load() override
    {
        const MeshData& m = scene_.floor;
        vb_ = MakeBuffer(m.vertices.data(), m.vertices.size() * sizeof(Vertex), D3D11_BIND_VERTEX_BUFFER);
        ib_ = MakeBuffer(m.indices.data(), m.indices.size() * sizeof(uint32_t), D3D11_BIND_INDEX_BUFFER);
        cb_ = MakeConstantBuffer(sizeof(Mat4));
        EnableDepth();

        texture_ = CreateTexture(scene_.mips);
        tinted_ = CreateTexture(scene_.tinted);
        samplers_[kPoint] = CreateSampler(D3D11_FILTER_MIN_MAG_MIP_POINT, 0);
        samplers_[kBilinear] = CreateSampler(D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT, 0);
        samplers_[kTrilinear] = CreateSampler(D3D11_FILTER_MIN_MAG_MIP_LINEAR, D3D11_FLOAT32_MAX);
        samplers_[kAnisotropic] = CreateSampler(D3D11_FILTER_ANISOTROPIC, D3D11_FLOAT32_MAX);

        ComPtr<ID3DBlob> vsCode = Compile(L"S8.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S8.hlsl", "PSMain", "ps_5_0").Get());
        const D3D11_INPUT_ELEMENT_DESC elements[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, pos), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        Check(device->CreateInputLayout(elements, 2, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &layout_), L"CreateInputLayout");
    }

    void Draw(const FrameInput& in) override
    {
        const float sky[4] = { 0.10f, 0.13f, 0.20f, 1 };
        BeginBackBuffer(sky, true);

        const Mat4 worldViewProj = scene_.Update(in);
        UpdateBuffer(cb_.Get(), &worldViewProj, sizeof(Mat4));

        const UINT stride = sizeof(Vertex), offset = 0;
        context->IASetVertexBuffers(0, 1, vb_.GetAddressOf(), &stride, &offset);
        context->IASetIndexBuffer(ib_.Get(), DXGI_FORMAT_R32_UINT, 0);
        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(vs_.Get(), nullptr, 0);
        context->VSSetConstantBuffers(0, 1, cb_.GetAddressOf());
        context->PSSetShader(ps_.Get(), nullptr, 0);
        // [S8] 같은 텍스처, 같은 셰이더. 샘플러만 바꿔 끼운다
        context->PSSetShaderResources(0, 1, (in.On('M') ? tinted_ : texture_).GetAddressOf());
        context->PSSetSamplers(0, 1, samplers_[Scene::FilterMode(in)].GetAddressOf());
        context->DrawIndexed(UINT(scene_.floor.indices.size()), 0, 0);
    }
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    S8 app;
    return RunApp(instance, L"S8 DX11", L"" STUDY_KEYS, app);
}
