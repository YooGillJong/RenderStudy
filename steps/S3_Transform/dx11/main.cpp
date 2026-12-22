// S3 · 상수 버퍼와 2D 변환 (DX11)
// 새로 배우는 것: 매 프레임 바뀌는 값을 상수 버퍼로 셰이더에 넘기기
#include "dx11_app.h"
#include "scene.h"
#include <cstddef>
#include <cstring>

struct PerObject       // HLSL의 cbuffer와 바이트 배치가 같아야 한다
{
    Mat4 transform;
};
static_assert(sizeof(PerObject) % 16 == 0, "상수 버퍼 크기는 16바이트의 배수");

class S3 final : public Dx11App
{
    Scene scene_;
    ComPtr<ID3D11Buffer>       vb_, cb_;
    ComPtr<ID3D11VertexShader> vs_;
    ComPtr<ID3D11PixelShader>  ps_;
    ComPtr<ID3D11InputLayout>  layout_;

    void Load() override
    {
        vb_ = MakeBuffer(kTriangle, sizeof(kTriangle), D3D11_BIND_VERTEX_BUFFER);

        // [S3] CPU가 매 프레임 고쳐 쓰는 버퍼: DYNAMIC + CPU_ACCESS_WRITE
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = sizeof(PerObject);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        Check(device->CreateBuffer(&bd, nullptr, &cb_), L"상수 버퍼 생성");

        ComPtr<ID3DBlob> vsCode = Compile(L"S3.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S3.hlsl", "PSMain", "ps_5_0").Get());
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

        // [S3] 정점 버퍼는 그대로 두고, 행렬 하나(64바이트)만 새로 올린다.
        // WRITE_DISCARD: 이전 내용은 버려도 된다 → GPU가 아직 읽는 중이어도 기다리지 않는다
        const PerObject data{ scene_.Update(in) };
        D3D11_MAPPED_SUBRESOURCE mapped{};
        Check(context->Map(cb_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), L"Map");
        std::memcpy(mapped.pData, &data, sizeof(data));
        context->Unmap(cb_.Get(), 0);
        context->VSSetConstantBuffers(0, 1, cb_.GetAddressOf());

        const UINT stride = sizeof(Vertex), offset = 0;
        context->IASetVertexBuffers(0, 1, vb_.GetAddressOf(), &stride, &offset);
        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(vs_.Get(), nullptr, 0);
        context->PSSetShader(ps_.Get(), nullptr, 0);
        context->Draw(3, 0);
    }
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    S3 app;
    return RunApp(instance, L"S3 DX11", L"" STUDY_KEYS, app);
}
