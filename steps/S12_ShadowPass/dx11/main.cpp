// S12 · 그림자 맵: 깊이 패스 (DX11)
// 새로 배우는 것: 한 프레임에 두 번 그리기, 깊이를 텍스처로 읽기(DSV + SRV), 리소스 충돌 피하기
#include "gpu_mesh.h"
#include "scene.h"

class S12 final : public MeshApp
{
    Scene scene_;
    std::vector<GpuMesh>       meshes_;
    ComPtr<ID3D11Buffer>       objectCB_, frameCB_;
    ComPtr<ID3D11VertexShader> vs_;
    ComPtr<ID3D11PixelShader>  ps_;
    ComPtr<ID3D11InputLayout>  layout_;
    ComPtr<ID3D11Buffer>             lightCB_;                // [S12] 광원 시점의 PerFrame
    ComPtr<ID3D11DepthStencilView>   shadowDSV_;              // [S12] 같은 텍스처를 쓰기용으로 보는 뷰
    ComPtr<ID3D11ShaderResourceView> shadowSRV_;              // [S12] 같은 텍스처를 읽기용으로 보는 뷰
    ComPtr<ID3D11VertexShader>       screenVS_;
    ComPtr<ID3D11PixelShader>        screenPS_;
    ComPtr<ID3D11DepthStencilState>  noDepth_;

    void CreateShadowMap()
    {
        D3D11_TEXTURE2D_DESC t{};
        t.Width = t.Height = kShadowSize;
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_R32_TYPELESS;                  // 형식은 뷰가 정한다
        t.SampleDesc = { 1, 0 };
        t.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
        ComPtr<ID3D11Texture2D> texture;
        Check(device->CreateTexture2D(&t, nullptr, &texture), L"그림자 맵 생성");

        D3D11_DEPTH_STENCIL_VIEW_DESC dv{};
        dv.Format = DXGI_FORMAT_D32_FLOAT;                    // 깊이로 쓸 때
        dv.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        Check(device->CreateDepthStencilView(texture.Get(), &dv, &shadowDSV_), L"그림자 DSV 생성");
        D3D11_SHADER_RESOURCE_VIEW_DESC sv{};
        sv.Format = DXGI_FORMAT_R32_FLOAT;                    // 셰이더에서 읽을 때
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        sv.Texture2D.MipLevels = 1;
        Check(device->CreateShaderResourceView(texture.Get(), &sv, &shadowSRV_), L"그림자 SRV 생성");
    }

    void Load() override
    {
        try { scene_.Load(); }
        catch (const std::exception& e) { Fatal(L"모델 로딩 실패\n" + FromUtf8(e.what())); }
        for (const MeshData& m : scene_.meshes) meshes_.push_back(Upload(m));

        objectCB_ = MakeConstantBuffer(sizeof(PerObject));
        frameCB_ = MakeConstantBuffer(sizeof(PerFrame));
        EnableDepth();
        lightCB_ = MakeConstantBuffer(sizeof(PerFrame));
        CreateShadowMap();
        ComPtr<ID3DBlob> vsCode = Compile(L"S12.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S12.hlsl", "PSMain", "ps_5_0").Get());
        layout_ = MakeMeshLayout(vsCode.Get());

        screenVS_ = MakeVS(Compile(L"S12.hlsl", "ScreenVS", "vs_5_0").Get());
        screenPS_ = MakePS(Compile(L"S12.hlsl", "ScreenPS", "ps_5_0").Get());
        D3D11_DEPTH_STENCIL_DESC ds{};                        // 확인용 화면은 깊이와 무관하게 위에 덮는다
        Check(device->CreateDepthStencilState(&ds, &noDepth_), L"DepthStencilState 생성");
    }

    void DrawItems(const std::vector<DrawItem>& items)
    {
        for (const DrawItem& item : items)
        {
            meshes_[item.mesh].Bind(context.Get());
            for (const SubMesh& part : meshes_[item.mesh].parts)
            {
                PerObject object = item.object;
                object.color = Vec4(part.color, object.color.w);
                UpdateBuffer(objectCB_.Get(), &object, sizeof(object));
                context->DrawIndexed(part.count, part.first, 0);
            }
        }
    }

    void Draw(const FrameInput& in) override
    {
        PerFrame frame, light;
        const std::vector<DrawItem> items = scene_.Update(in, frame, light);
        UpdateBuffer(frameCB_.Get(), &frame, sizeof(frame));
        UpdateBuffer(lightCB_.Get(), &light, sizeof(light));

        // 두 패스가 공유하는 상태
        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(vs_.Get(), nullptr, 0);

        // ---------------- 패스 1: 광원 시점 → 그림자 맵 (깊이만)
        // 지난 프레임에 읽기용으로 묶어 둔 SRV를 먼저 푼다. 같은 텍스처를 읽으면서 쓸 수는 없다
        ID3D11ShaderResourceView* none = nullptr;
        context->PSSetShaderResources(0, 1, &none);
        context->ClearDepthStencilView(shadowDSV_.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
        context->OMSetRenderTargets(0, nullptr, shadowDSV_.Get());            // 색 버퍼 없음
        const D3D11_VIEWPORT shadowVp{ 0, 0, float(kShadowSize), float(kShadowSize), 0, 1 };
        context->RSSetViewports(1, &shadowVp);                                // 화면이 아니라 그림자 맵 크기
        context->PSSetShader(nullptr, nullptr, 0);                            // 색이 필요 없으니 PS도 없다
        ID3D11Buffer* lightCbs[] = { objectCB_.Get(), lightCB_.Get() };
        context->VSSetConstantBuffers(0, 2, lightCbs);
        DrawItems(items);

        // ---------------- 패스 2: 카메라 시점 → 화면
        const float background[4] = { 0.01f, 0.01f, 0.02f, 1 };
        BeginBackBuffer(background, true);                                    // 렌더 타겟과 뷰포트가 화면으로 돌아온다
        ID3D11Buffer* frameCbs[] = { objectCB_.Get(), frameCB_.Get() };
        context->VSSetConstantBuffers(0, 2, frameCbs);
        context->PSSetConstantBuffers(0, 2, frameCbs);
        context->PSSetShader(ps_.Get(), nullptr, 0);
        DrawItems(items);

        // ---------------- 확인용: 그림자 맵을 화면 왼쪽 위에 그린다
        // 이제 DSV가 풀렸으므로 같은 텍스처를 SRV로 읽을 수 있다
        const float size = std::floor(height * 0.4f);
        const D3D11_VIEWPORT inset{ 8, 8, size, size, 0, 1 };
        context->RSSetViewports(1, &inset);
        context->OMSetDepthStencilState(noDepth_.Get(), 0);
        context->VSSetShader(screenVS_.Get(), nullptr, 0);
        context->PSSetShader(screenPS_.Get(), nullptr, 0);
        context->PSSetShaderResources(0, 1, shadowSRV_.GetAddressOf());
        context->Draw(3, 0);
        context->OMSetDepthStencilState(nullptr, 0);                          // 다음 프레임을 위해 기본값으로
    }
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    S12 app;
    return RunApp(instance, L"S12 DX11", L"" STUDY_KEYS, app);
}
