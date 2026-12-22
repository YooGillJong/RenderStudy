#pragma pack_matrix(row_major)

cbuffer PerObject : register(b0)
{
    float4x4 gWorld;
    float4x4 gNormalMatrix;
    float4   gColor;
};
cbuffer PerFrame : register(b1)
{
    float4x4 gViewProj;
    float3   gCameraPos;  float gShininess;
    float3   gLightPos;   float gLightRange;
    float3   gLightColor; float gPad0;
    float3   gAmbient;    float gPad1;
    int      gGouraud; int gPhong; int gNoSpecular; int gPad2;
};

// 월드 공간의 한 점이 받는 빛. 정점에서도, 픽셀에서도 부를 수 있다.
float3 Shade(float3 position, float3 N)
{
    float3 toLight = gLightPos - position;
    float  d = length(toLight);
    float3 L = toLight / d;                                  // 점광원: 위치마다 방향이 다르다
    float3 V = normalize(gCameraPos - position);             // 표면 → 카메라

    // 거리 제곱에 반비례. 범위 끝에서는 정확히 0이 되게 창 함수를 곱한다
    float  ratio = d / gLightRange;
    float  window = saturate(1.0f - ratio * ratio * ratio * ratio);
    float  attenuation = window * window / (d * d + 1.0f);

    float  diffuse = saturate(dot(N, L));
    float  specular = 0.0f;
    if (diffuse > 0.0f && !gNoSpecular)                      // 빛이 닿지 않는 면에는 하이라이트도 없다
    {
        if (gPhong)                                          // [실험 P] 반사 벡터와 시선의 각도
            specular = pow(saturate(dot(reflect(-L, N), V)), gShininess / 4.0f);
        else                                                 // Blinn-Phong: 하프 벡터와 법선의 각도
            specular = pow(saturate(dot(N, normalize(L + V))), gShininess);
    }
    // 비금속의 하이라이트는 물체 색이 아니라 빛의 색이다
    return gColor.rgb * gAmbient + (gColor.rgb * diffuse + 0.35f * specular) * gLightColor * attenuation;
}

struct VSIn { float3 pos : POSITION; float3 normal : NORMAL; float2 uv : TEXCOORD; };
struct VSOut
{
    float4 pos      : SV_POSITION;
    float3 worldPos : TEXCOORD0;                             // PS에서 L과 V를 구하려면 위치가 필요하다
    float3 normal   : NORMAL;
    float3 lit      : COLOR;                                 // Gouraud일 때만 쓴다
};

VSOut VSMain(VSIn i)
{
    VSOut o;
    float4 world = mul(float4(i.pos, 1.0f), gWorld);
    o.pos = mul(world, gViewProj);
    o.worldPos = world.xyz;
    o.normal = normalize(mul(float4(i.normal, 0.0f), gNormalMatrix).xyz);
    o.lit = gGouraud ? Shade(o.worldPos, o.normal) : float3(0, 0, 0);   // [실험 G] 정점에서 미리 계산
    return o;
}

float4 PSMain(VSOut i) : SV_TARGET
{
    if (gColor.w > 0.5f) return float4(gColor.rgb, 1.0f);    // 광원 표시용 큐브
    if (gGouraud)        return float4(i.lit, 1.0f);         // 정점의 결과를 보간만 한다
    return float4(Shade(i.worldPos, normalize(i.normal)), 1.0f);
}
