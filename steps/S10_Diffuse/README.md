# S10 · 법선과 디퓨즈 조명

**목표:** 면이 빛을 향한 정도로 밝기를 정합니다.

![S10 실행 결과](../../docs/images/S10_Diffuse.png)

개념 정리: [개념 노트 S10](https://claude.ai/artifact/M3Y51Ek2RKznkaqb82rvbe#s10)

## 코드 읽기

먼저 `scene.h`(두 백엔드가 공유) → `dx11/S10.hlsl`과 `dx11/main.cpp` → `software/render.cpp` 순서로 보세요. 이 단계에서 새로 생긴 부분에는 `[S10]`, 실험 위치에는 `[실험 키]` 주석이 있습니다.

### 상수 버퍼가 둘로 나뉩니다

- **PerFrame (b1)**: 카메라, 빛. 프레임당 한 번 갱신합니다.
- **PerObject (b0)**: World, 법선 행렬, 재질 색. 물체와 재질마다 갱신합니다.

HLSL은 값이 16바이트 경계를 넘지 않게 배치하므로, `Vec3` 뒤마다 `float pad`를 넣어 C++ 쪽 배치를 맞췄습니다. `static_assert`가 크기를 검사합니다.

### 셰이더 (`S10.hlsl`과 `render.cpp`가 한 줄씩 대응합니다)

```hlsl
float3 N = normalize(i.normal);            // 보간하면 길이가 줄어든다 → 다시 정규화
float  diffuse = saturate(dot(N, -gLightDir));
return color * (ambient + lightColor * diffuse);
```

- `gLightDir`는 빛이 **나아가는** 방향이라 부호를 뒤집어 "표면 → 광원"으로 만듭니다.
- 법선은 w = 0으로 변환합니다. 방향이라 이동이 적용되면 안 됩니다.

### 법선 행렬

축마다 배율이 다르면 World로 변환한 법선이 표면과 수직이 아니게 됩니다. `NormalMatrix()`가 역전치 행렬을 만듭니다. 3×3 여인수를 행렬식으로 나눈 것이 곧 역행렬의 전치라서, 역행렬을 구하고 뒤집을 필요가 없습니다.

## 실험

실행 중에 키를 누르면 켜지고, 다시 누르면 꺼집니다.

| 키 | 바뀌는 것 | 보이는 것 |
|---|---|---|
| B | 법선을 색으로 | 조명이 이상할 때 가장 먼저 확인할 화면입니다 |
| X | 비균등 스케일 (납작하게) | 역전치 행렬 덕분에 명암이 올바릅니다 |
| X + M | 법선에 World를 그대로 사용 | 그늘이 실제보다 훨씬 넓게 번집니다 |
| H | PS에서 정규화 빼기 | 삼각형 안쪽이 미세하게 어두워집니다. 이 모델은 삼각형이 작아 차이가 거의 안 보입니다 |

---
← [S9](../S9_Obj/README.md) · [S11](../S11_Specular/README.md) →
