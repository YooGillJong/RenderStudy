# S0 · 창과 화면 지우기

**목표:** 창을 만들고, 매 프레임 백버퍼를 한 색으로 지운 뒤 화면에 내보냅니다. 셰이더, 정점, 깊이는 아직 없습니다.

개념 정리: [개념 노트 S0](https://claude.ai/artifact/M3Y51Ek2RKznkaqb82rvbe#s0)

## 파일

| 파일 | 내용 |
|---|---|
| `common/ClearColor.h` | 시간에 따른 지우기 색. **두 백엔드가 같은 함수를 씁니다** |
| `dx11/main.cpp` | Win32 창, Device/Context/SwapChain, RTV, Clear, Present, 리사이즈 |
| `software/Framebuffer.h/.cpp` | 픽셀 배열 = 백버퍼, `Clear` = 배열 채우기, PPM 저장 |
| `software/main_win32.cpp` | 같은 루프, Present 대신 `StretchDIBits`로 창에 복사 |
| `software/main_headless.cpp` | 창 없이 이미지로 출력하고 결과를 자동 검사 (모든 OS) |

## 두 백엔드 대응표

| 하는 일 | DX11 | 소프트웨어 |
|---|---|---|
| 그릴 곳 | 스왑체인 백버퍼 텍스처 + RTV | `Framebuffer::pixels` (`std::vector<uint32_t>`) |
| 지우기 | `ClearRenderTargetView(rtv, color)` | `Framebuffer::Clear(color)` |
| 화면에 내보내기 | `IDXGISwapChain::Present(1, 0)` | `StretchDIBits` (창) 또는 `SavePPM` (파일) |
| 크기 변경 | RTV 해제 → `ResizeBuffers` → RTV 재생성 | `Framebuffer::Resize` |
| VSync | Present의 첫 인자 | 없음 (CPU가 할 수 있는 만큼 빠르게 돎) |

## 빌드와 실행 (Windows)

저장소 루트에서:

```bat
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug
build\steps\S0_Clear\Debug\S0_dx11.exe
build\steps\S0_Clear\Debug\S0_software.exe
build\steps\S0_Clear\Debug\S0_software_headless.exe
```

## 동작 확인 체크리스트

- [ ] `S0_dx11.exe`: 창 색이 천천히 바뀝니다. 제목 표시줄에 크기와 FPS가 보입니다.
- [ ] `S0_dx11.exe`: **V**를 누르면 VSync가 꺼지고 FPS가 모니터 주사율(60/144 등)보다 크게 올라갑니다.
- [ ] `S0_dx11.exe`: 창 크기를 바꾸거나 최소화했다 복원해도 오류가 없고, 제목의 크기가 바뀝니다.
- [ ] `S0_software.exe`: DX11과 **같은 시각에 같은 색**으로 바뀝니다. 두 창을 나란히 띄워 비교해 보세요.
- [ ] `S0_software_headless.exe`: `결과: PASS`가 출력되고 `s0_t0.ppm` 등 이미지 3개가 생깁니다.
- [ ] Debug 빌드에서 VS 출력 창에 D3D11 오류 메시지가 없습니다.

## 망가뜨려 볼 실험

각 실험은 코드에 `[실험 N]` 주석으로 위치를 표시해 두었습니다. 하나씩 바꿔 보고, 확인한 뒤 되돌리세요.

1. **RTV 해제 빼기** (`dx11/main.cpp`의 `Resize`): `g.rtv.Reset();`을 주석 처리하고 창 크기를 바꿉니다.
   → `ResizeBuffers 실패`(HRESULT `0x887A0001`, `DXGI_ERROR_INVALID_CALL`) 오류 창이 뜹니다. 뷰가 백버퍼를 붙잡고 있으면 크기를 바꿀 수 없습니다.
2. **VSync 비교** (`RenderFrame`의 `Present`): V 키로 켜고 끄며 FPS와 CPU·GPU 사용량(작업 관리자)을 비교합니다.
3. **GetMessage로 바꾸기** (메인 루프): `PeekMessageW(...)`를 `GetMessageW(&msg, nullptr, 0, 0)`으로 바꿉니다.
   → 마우스를 움직일 때만 색이 바뀝니다. 메시지가 없으면 GetMessage가 기다리느라 렌더 루프가 멈추기 때문입니다.
4. **소프트웨어: 리사이즈 빼기** (`software/main_win32.cpp`의 `WM_SIZE`): `g_fb.Resize(...)`를 주석 처리하고 창을 키웁니다.
   → 제목의 배열 크기는 그대로인데 화면은 늘어나 보입니다. `StretchDIBits`가 작은 배열을 창 크기로 늘려 그리기 때문입니다.

## 이해 점검

1. RTV는 화면에 띄우는 장치인가요? 아니라면 무엇이 화면에 띄우나요?
2. `ClearRenderTargetView` 전에 `OMSetRenderTargets`를 호출하지 않아도 되는 이유는?
3. 소프트웨어 렌더러의 픽셀 `0xAARRGGBB`와 DX11 스왑체인의 `R8G8B8A8_UNORM`은 메모리에서 바이트 순서가 어떻게 다른가요?

답은 개념 노트와 이 단계의 코드 주석에 있습니다.

## 다음 단계

S1 · 첫 삼각형: 정점 버퍼, 셰이더, 뷰포트, `OMSetRenderTargets`, `Draw`. 소프트웨어 렌더러에서는 엣지 함수로 첫 래스터라이저를 만듭니다.
