# RenderStudy

렌더링 파이프라인을 한 단계씩 직접 구현하며 익히는 학습 저장소입니다. 단계마다 같은 내용을 여러 백엔드로 만들어 비교합니다.

- **Phase A:** DX11 + 소프트웨어 렌더러 (지금 진행 중)
- **Phase B:** DX12
- **Phase C:** Vulkan

학습 자료: [개념 노트](https://claude.ai/artifact/M3Y51Ek2RKznkaqb82rvbe) · [인터랙티브 파이프라인](https://claude.ai/artifact/MYZTbB1VsSStgxQ3Jgry4T)

## 진행 상황

| 단계 | 내용 | DX11 | 소프트웨어 |
|---|---|---|---|
| [S0](steps/S0_Clear/README.md) | 창과 화면 지우기 | ✅ 작성 | ✅ 작성 · 자동 검사 |
| S1 | 첫 삼각형 (NDC) | | |
| S2 | 정점 색 보간 | | |
| S3 | 상수 버퍼 + 2D 변환 | | |
| S4 | 3D 큐브 + 카메라 + 원근 | | |
| S5 | 깊이 버퍼 | | |
| S6 | 컬링·와이어프레임 | | |
| S7 | 텍스처: UV → 텍셀 | | |
| S8 | 텍셀 필터링 + 밉맵 | | |
| S9 | OBJ 로딩 → 사영 | | |
| S10 | 법선 + 디퓨즈 조명 | | |
| S11 | 스페큘러 + 점광원 | | |
| S12 | 그림자 맵: 깊이 패스 | | |
| S13 | 그림자 맵: 비교 + 필터링 | | |

## 구조

```
steps/
  S0_Clear/
    common/     두 백엔드가 공유하는 장면 데이터 (렌더러와 무관)
    dx11/       Direct3D 11
    software/   CPU 소프트웨어 렌더러 (코어는 OS 무관, 출력만 OS별)
```

단계마다 폴더가 독립되어 있어서 이전 단계 코드는 그대로 남습니다. 같은 파일을 단계별로 비교하면 무엇이 추가됐는지 보입니다.

## 빌드

**Windows** (Visual Studio 2022, CMake 3.20 이상):

```bat
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug
```

**Linux / macOS** (소프트웨어 렌더러 헤드리스만):

```bash
cmake -S . -B build && cmake --build build
./build/steps/S0_Clear/S0_software_headless
```

## 검증 방식

- **소프트웨어 렌더러:** 헤드리스 실행 파일이 결과 이미지(PPM)를 저장하고 픽셀을 자동 검사합니다. Linux에서 실행해 `PASS`를 확인했습니다.
- **DX11:** Linux에서 MinGW로 Windows 실행 파일까지 빌드되는 것(경고 없음)을 확인했습니다. 화면 결과는 각 단계 README의 체크리스트로 Windows에서 직접 확인합니다.
