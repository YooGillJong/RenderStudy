#pragma once
#include "win32/run_app.h"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <vector>

using Microsoft::WRL::ComPtr;

// S0에서 만든 디바이스·스왑체인·RTV·리사이즈를 정리한 기반 클래스.
// 각 단계는 Load()에서 리소스를 만들고 Draw()에서 그린다.
class Dx11App : public IApp
{
public:
    void Init(HWND hwnd, const Options& options) final;
    void Resize(int width, int height) final;
    void Render(const FrameInput& in) final { Draw(in); }
    bool Capture(const std::string& path) final;
    void Present(bool vsync) final;

protected:
    virtual void Load() = 0;
    virtual void Draw(const FrameInput& in) = 0;
    virtual void OnResize() {}                       // 화면 크기에 맞춘 리소스를 다시 만들 때

    // --- 도우미 ---
    // 실행 파일 옆 shaders/ 폴더의 HLSL을 컴파일한다. define은 셰이더 변형을 만들 때 쓴다.
    ComPtr<ID3DBlob> Compile(const wchar_t* file, const char* entry, const char* profile, const char* define = nullptr);
    ComPtr<ID3D11VertexShader> MakeVS(ID3DBlob* code);
    ComPtr<ID3D11PixelShader>  MakePS(ID3DBlob* code);
    ComPtr<ID3D11Buffer> MakeBuffer(const void* data, size_t bytes, UINT bindFlags);          // IMMUTABLE
    ComPtr<ID3D11Buffer> MakeConstantBuffer(size_t bytes);                                     // DYNAMIC
    void UpdateBuffer(ID3D11Buffer* buffer, const void* data, size_t bytes);                   // Map(DISCARD)
    ComPtr<ID3D11RasterizerState> MakeRasterizer(D3D11_FILL_MODE fill, D3D11_CULL_MODE cull, bool frontCCW = false);

    void EnableDepth() { useDepth_ = true; CreateDepth(); }     // S5에서 만든 깊이 버퍼 (S6부터 사용)
    // 백버퍼(와 깊이)를 지우고 바인딩한다. srgb = true면 쓸 때 감마를 입히는 뷰를 쓴다 (S7부터)
    void BeginBackBuffer(const float color[4], bool srgb = false);

    ComPtr<ID3D11Device>           device;
    ComPtr<ID3D11DeviceContext>    context;
    ComPtr<ID3D11RenderTargetView> rtv, rtvSrgb;
    ComPtr<ID3D11DepthStencilView> dsv;
    int width = 0, height = 0;

private:
    void CreateTargets();
    void CreateDepth();
    ComPtr<ID3D11Texture2D> BackBuffer();
    ComPtr<IDXGISwapChain1> swapChain_;
    ComPtr<ID3D11Texture2D> offscreen_;     // 캡처 모드에서 백버퍼 대신 쓰는 텍스처
    bool capturing_ = false;
    bool useDepth_ = false;
};
