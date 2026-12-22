// S2 · 정점 색 보간 (DX11)
// 새로 배우는 것: 정점 속성 추가(COLOR), VS → PS로 값 넘기기, 보간 한정자
#include "dx11_app.h"
#include "scene.h"
#include <cstddef>

class S2 final : public Dx11App
{
    ComPtr<ID3D11Buffer>       vb_;
    ComPtr<ID3D11VertexShader> vs_, vsFlat_;
    ComPtr<ID3D11PixelShader>  ps_, psFlat_;
    ComPtr<ID3D11InputLayout>  layout_;

    void Load() override
    {
        vb_ = MakeBuffer(kTriangle, sizeof(kTriangle), D3D11_BIND_VERTEX_BUFFER);

        ComPtr<ID3DBlob> vsCode = Compile(L"S2.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S2.hlsl", "PSMain", "ps_5_0").Get());
        // 같은 파일을 FLAT 매크로를 켜고 한 번 더 컴파일 → 보간하지 않는 변형
        vsFlat_ = MakeVS(Compile(L"S2.hlsl", "VSMain", "vs_5_0", "FLAT").Get());
        psFlat_ = MakePS(Compile(L"S2.hlsl", "PSMain", "ps_5_0", "FLAT").Get());

        // 정점 24바이트: 0~11 = 위치, 12~23 = 색
        const D3D11_INPUT_ELEMENT_DESC elements[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, pos), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, color), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        Check(device->CreateInputLayout(elements, 2, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &layout_), L"CreateInputLayout");
    }

    void Draw(const FrameInput& in) override
    {
        const float background[4] = { 0.10f, 0.10f, 0.15f, 1 };
        BeginBackBuffer(background);     // Clear + OMSetRenderTargets + 뷰포트 (S1에서 직접 한 것)

        const bool flat = in.On('N');    // [실험 N]
        const UINT stride = sizeof(Vertex), offset = 0;
        context->IASetVertexBuffers(0, 1, vb_.GetAddressOf(), &stride, &offset);
        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(flat ? vsFlat_.Get() : vs_.Get(), nullptr, 0);
        context->PSSetShader(flat ? psFlat_.Get() : ps_.Get(), nullptr, 0);
        context->Draw(3, 0);
    }
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    S2 app;
    return RunApp(instance, L"S2 DX11", L"" STUDY_KEYS, app);
}
