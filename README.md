# RenderStudy

렌더링 파이프라인을 한 단계씩 직접 구현하며 익히는 학습 저장소입니다. 단계마다 같은 장면을 **DX11**과 **CPU 소프트웨어 렌더러**로 그려 비교합니다.

![S13: 그림자 맵](docs/images/S13_Shadow.png)

- **Phase A:** DX11 + 소프트웨어 렌더러 (S0~S13 작성 완료)
- **Phase B:** DX12 · **Phase C:** Vulkan (예정)

학습 자료: [개념 노트](https://claude.ai/artifact/M3Y51Ek2RKznkaqb82rvbe) · [인터랙티브 파이프라인](https://claude.ai/artifact/MYZTbB1VsSStgxQ3Jgry4T)

## 단계

각 단계의 README에 코드 설명과 실험 목록이 있습니다.

| 단계 | 내용 | 한 줄 요약 |
|---|---|---|
| [S0](steps/S0_Clear/README.md) | 창과 화면 지우기 | 메시지 루프, 스왑체인, Clear, Present |
| [S1](steps/S1_Triangle/README.md) | 첫 삼각형 | 정점 3개를 GPU에 올려 파이프라인을 처음으로 한 바퀴 돌립니다 |
| [S2](steps/S2_Interpolation/README.md) | 정점 색 보간 | 정점 3개의 색이 어떻게 픽셀 수만 개의 색이 되는지 봅니다 |
| [S3](steps/S3_Transform/README.md) | 상수 버퍼와 2D 변환 | 정점 버퍼는 그대로 두고 행렬 하나만 매 프레임 바꿔서 움직입니다 |
| [S4](steps/S4_Perspective/README.md) | 3D 큐브, 카메라, 원근 | 좌표가 Local → World → View → Clip → NDC → 화면으로 가는 전체 과정을 만듭니다 |
| [S5](steps/S5_Depth/README.md) | 깊이 버퍼 | 픽셀마다 가장 가까운 깊이를 기억합니다 |
| [S6](steps/S6_Culling/README.md) | 컬링과 와이어프레임 | 삼각형의 앞뒤를 화면에서의 감김 방향으로 구분합니다 |
| [S7](steps/S7_Texture/README.md) | 텍스처 매핑: UV → 텍셀 | UV 좌표로 텍스처의 텍셀을 찾아 픽셀에 입힙니다 |
| [S8](steps/S8_Mipmap/README.md) | 텍셀 필터링과 밉맵 | 픽셀 하나에 텍셀 여러 개가 들어갈 때 무엇을 읽어야 하는지 배웁니다 |
| [S9](steps/S9_Obj/README.md) | OBJ 파일 로딩과 사영 | 파일의 정점을 읽어 S4와 같은 경로로 화면에 올립니다 |
| [S10](steps/S10_Diffuse/README.md) | 법선과 디퓨즈 조명 | 면이 빛을 향한 정도로 밝기를 정합니다 |
| [S11](steps/S11_Specular/README.md) | 스페큘러와 점광원 | 보는 위치에 따라 움직이는 하이라이트와, 위치가 있는 빛을 추가합니다 |
| [S12](steps/S12_ShadowPass/README.md) | 그림자 맵: 깊이 패스 | 광원 시점에서 장면을 한 번 더 그려 깊이를 텍스처에 저장합니다 |
| [S13](steps/S13_Shadow/README.md) | 그림자 맵: 비교와 필터링 | 화면의 점을 광원 공간으로 옮겨, 광원에서 본 깊이와 비교합니다 |

## 빌드와 실행 (Windows)

Visual Studio 2022와 CMake 3.20 이상이 필요합니다. 외부 라이브러리는 없습니다.

```bat
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
build\bin\Release\S1_dx11.exe
build\bin\Release\S1_software.exe
```

`S1`을 `S2`~`S13`으로 바꾸면 됩니다. 소프트웨어 렌더러는 Debug에서 많이 느리므로 Release를 권합니다. DX11 오류 메시지를 보고 싶을 때는 Debug로 빌드하세요.

**공통 키:** Space 시간 정지 · V VSync · Esc 종료. 단계별 실험 키는 창 제목에 나옵니다.

## 구조

```
common/
  math3d.h, camera.h, mesh.h     수학, 카메라, 메시 (렌더러와 무관)
  obj_loader.h                   OBJ → MeshData (S9)
  win32/run_app                  창과 메시지 루프 (S0에서 만든 것)
  dx11/dx11_app                  디바이스, 스왑체인, 리사이즈 (S0, S5에서 만든 것)
  software/rasterizer.h          S1~S7에서 만든 래스터라이저를 정리한 것 (S8부터 사용)
steps/S1_Triangle/ ...
  scene.h                        두 백엔드가 공유하는 장면
  dx11/                          main.cpp + HLSL
  software/render.cpp            CPU 렌더러
```

S1~S7의 `software/render.cpp`는 단계마다 전체 코드를 담고 있습니다. 앞 단계 파일과 비교하면 무엇이 늘었는지 바로 보입니다.

**수학 규약:** 행 벡터(`v * M`), 왼손 좌표계, NDC z 0~1. HLSL은 `row_major`로 맞춰 행렬을 전치하지 않습니다.

## 창 없이 결과 확인하기

모든 실행 파일이 같은 옵션을 받습니다. 특정 시각의 화면을 PPM 이미지로 저장하고 끝납니다.

```bat
S13_dx11.exe     --capture dx.ppm --time 1 --keys P --size 640x360
S13_headless.exe --capture sw.ppm --time 1 --keys P --size 640x360
python tools\compare_ppm.py dx.ppm sw.ppm
```

`*_headless`는 Linux와 macOS에서도 빌드됩니다. macOS에서는 S9 이후의 `assets/` 폴더를 실행 위치에 두어야 합니다.

## 검증한 것과 하지 않은 것

- Linux에서 MinGW로 빌드해 **Wine**에서 DX11 실행 파일을 돌리고, 같은 시각의 소프트웨어 결과와 픽셀 단위로 비교했습니다. 480×300 크기의 기본 화면에서 오차가 3/255를 넘는 픽셀은 모든 단계에서 0.1% 미만입니다.
- 셰이더는 Microsoft의 `d3dcompiler_47.dll`로도 컴파일했습니다.
- 창 모드의 키 입력, 크기 변경, 최소화, 종료를 S1~S13에서 확인했습니다.
- **실제 Windows, Visual Studio(MSVC) 빌드, GPU, D3D11 디버그 레이어로는 확인하지 않았습니다.** 특히 스왑체인의 sRGB 출력(S7부터)은 Wine이 지원하지 않아 오프스크린 텍스처로만 검증했습니다.
