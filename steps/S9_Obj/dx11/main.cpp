// S9 · OBJ 파일 로딩과 사영 (DX11)
// 새로 배우는 것: 파일에서 온 메시를 재질(서브메시)별로 나눠 그리기. 로더는 common/obj_loader.h
#include "gpu_mesh.h"
#include "scene.h"

class S9 final : public MeshApp
{
    Scene scene_;
    GpuMesh model_, unflipped_;
    ComPtr<ID3D11Buffer>          cb_;
    ComPtr<ID3D11VertexShader>    vs_;
    ComPtr<ID3D11PixelShader>     ps_;
    ComPtr<ID3D11InputLayout>     layout_;
    ComPtr<ID3D11RasterizerState> solid_, wire_;

    void Load() override
    {
        try { scene_.Load(); }
        catch (const std::exception& e) { Fatal(L"모델 로딩 실패 (assets/model.obj 확인)\n" + FromUtf8(e.what())); }

        model_ = Upload(scene_.model);
        unflipped_ = Upload(scene_.unflipped);
        cb_ = MakeConstantBuffer(sizeof(PerObject));
        EnableDepth();
        solid_ = MakeRasterizer(D3D11_FILL_SOLID, D3D11_CULL_BACK);
        wire_ = MakeRasterizer(D3D11_FILL_WIREFRAME, D3D11_CULL_BACK);
        ComPtr<ID3DBlob> vsCode = Compile(L"S9.hlsl", "VSMain", "vs_5_0");
        vs_ = MakeVS(vsCode.Get());
        ps_ = MakePS(Compile(L"S9.hlsl", "PSMain", "ps_5_0").Get());
        layout_ = MakeMeshLayout(vsCode.Get());
    }

    void Draw(const FrameInput& in) override
    {
        const float background[4] = { 0.01f, 0.01f, 0.02f, 1 };
        BeginBackBuffer(background, true);
        scene_.camera.Update(in);

        context->IASetInputLayout(layout_.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(vs_.Get(), nullptr, 0);
        context->PSSetShader(ps_.Get(), nullptr, 0);
        context->VSSetConstantBuffers(0, 1, cb_.GetAddressOf());
        context->PSSetConstantBuffers(0, 1, cb_.GetAddressOf());     // 재질 색은 PS가 읽는다
        context->RSSetState(in.On('F') ? wire_.Get() : solid_.Get());

        const Mat4 world = scene_.World(in);
        PerObject data{ world * scene_.camera.ViewProj(in), NormalMatrix(world), {} };
        const GpuMesh& mesh = in.On('R') ? unflipped_ : model_;      // [실험 R]
        mesh.Bind(context.Get());
        for (const SubMesh& part : mesh.parts)                       // [S9] 재질마다: 색 교체 → 인덱스 일부만 Draw
        {
            data.color = Vec4(part.color, in.On('B') ? 1.0f : 0.0f);
            UpdateBuffer(cb_.Get(), &data, sizeof(data));
            context->DrawIndexed(part.count, part.first, 0);
        }
    }
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    S9 app;
    return RunApp(instance, L"S9 DX11", L"" STUDY_KEYS, app);
}
