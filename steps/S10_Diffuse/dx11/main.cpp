// S10 · 법선과 디퓨즈 조명 (DX11)
// 새로 배우는 것: 상수 버퍼 두 개(프레임/물체), 법선 행렬, PS에서 조명 계산
#include "gpu_mesh.h"
#include "scene.h"

class S10 final : public MeshApp
{
    Scene scene_;
    std::vector<GpuMesh>       meshes_;
    ComPtr<ID3D11Buffer>       objectCB_, frameCB_;
    ComPtr<ID3D11VertexShader> vs_;
    ComPtr<ID3D11PixelShader>  ps_;
    ComPtr<ID3D11InputLayout>  layout_;

    void Load() override
    {
        try { scene_.Load(); }
        catch (const std::exception& e) { Fatal(L"모델 로딩 실패\n" + FromUtf8(e.what())); }
        for (const MeshData& m : scene_.meshes) meshes_.push_back(Upload(m));

        objectCB_ = MakeConstantBuffer(sizeof(PerObject));
        frameCB_ = MakeConstantBuffer(sizeof(PerFrame));
        EnableDepth();
        ComPtr<ID3DBlob> vsCode = Compile(L"S10.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S10.hlsl", "PSMain", "ps_5_0").Get());
        layout_ = MakeMeshLayout(vsCode.Get());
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
        const float background[4] = { 0.01f, 0.01f, 0.02f, 1 };
        BeginBackBuffer(background, true);

        PerFrame frame;
        const std::vector<DrawItem> items = scene_.Update(in, frame);
        UpdateBuffer(frameCB_.Get(), &frame, sizeof(frame));       // 프레임당 한 번

        ID3D11Buffer* cbs[] = { objectCB_.Get(), frameCB_.Get() }; // b0, b1
        context->VSSetConstantBuffers(0, 2, cbs);
        context->PSSetConstantBuffers(0, 2, cbs);
        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(vs_.Get(), nullptr, 0);
        context->PSSetShader(ps_.Get(), nullptr, 0);
        DrawItems(items);
    }
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    S10 app;
    return RunApp(instance, L"S10 DX11", L"" STUDY_KEYS, app);
}
