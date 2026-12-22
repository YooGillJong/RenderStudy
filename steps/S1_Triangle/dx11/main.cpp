// S1 · 첫 삼각형 (DX11)
// 새로 배우는 것: 정점 버퍼, 셰이더, Input Layout, 뷰포트, Draw
#include "dx11_app.h"
#include "scene.h"

class S1 final : public Dx11App
{
    ComPtr<ID3D11Buffer>       vb_, vbReversed_;
    ComPtr<ID3D11VertexShader> vs_;
    ComPtr<ID3D11PixelShader>  ps_;
    ComPtr<ID3D11InputLayout>  layout_;

    void Load() override
    {
        // 1. 정점 버퍼: CPU 배열을 GPU 메모리로 복사한다. 이후 바뀌지 않으므로 IMMUTABLE
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = sizeof(kTriangle);
        bd.Usage = D3D11_USAGE_IMMUTABLE;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA init{ kTriangle, 0, 0 };
        Check(device->CreateBuffer(&bd, &init, &vb_), L"정점 버퍼 생성");
        init.pSysMem = kReversed;
        Check(device->CreateBuffer(&bd, &init, &vbReversed_), L"정점 버퍼 생성");

        // 2. 셰이더: HLSL → 바이트코드 → 셰이더 객체
        ComPtr<ID3DBlob> vsCode = Compile(L"S1.hlsl", "VSMain", "vs_5_0");
        ComPtr<ID3DBlob> psCode = Compile(L"S1.hlsl", "PSMain", "ps_5_0");
        Check(device->CreateVertexShader(vsCode->GetBufferPointer(), vsCode->GetBufferSize(), nullptr, &vs_), L"CreateVertexShader");
        Check(device->CreatePixelShader(psCode->GetBufferPointer(), psCode->GetBufferSize(), nullptr, &ps_), L"CreatePixelShader");

        // 3. Input Layout: "정점의 0번째 바이트부터 float 3개가 POSITION이다"
        //    VS 바이트코드를 함께 넘겨, 셰이더 입력과 맞는지 여기서 검사받는다
        const D3D11_INPUT_ELEMENT_DESC elements[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        Check(device->CreateInputLayout(elements, 1, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &layout_), L"CreateInputLayout");
    }

    void Draw(const FrameInput& in) override
    {
        const float background[4] = { 0.10f, 0.10f, 0.15f, 1 };
        context->ClearRenderTargetView(rtv.Get(), background);

        // --- OM: 어디에 그릴까. flip 모델은 Present마다 바인딩이 풀리므로 매 프레임 다시 묶는다
        context->OMSetRenderTargets(1, rtv.GetAddressOf(), nullptr);

        // --- IA: 정점을 어떻게 읽고 묶을까
        const UINT stride = sizeof(Vertex), offset = 0;
        ID3D11Buffer* vb = in.On('R') ? vbReversed_.Get() : vb_.Get();   // [실험 R]
        context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        // --- VS, PS: 실행할 셰이더
        context->VSSetShader(vs_.Get(), nullptr, 0);
        context->PSSetShader(ps_.Get(), nullptr, 0);

        // --- RS: NDC(-1~1)를 화면의 어느 픽셀 범위로 펼칠까. 기본값이 없으므로 꼭 설정한다
        const D3D11_VIEWPORT vp{ 0, 0, float(width), float(height), 0, 1 };
        context->RSSetViewports(1, &vp);

        // 지금까지 설정한 상태 전체로 파이프라인을 한 번 돌린다: 정점 3개
        context->Draw(3, 0);
    }
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    S1 app;
    return RunApp(instance, L"S1 DX11", L"" STUDY_KEYS, app);
}
