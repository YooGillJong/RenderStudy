#pragma pack_matrix(row_major)

Texture2D<float>       gShadowMap      : register(t0);
SamplerComparisonState gCompareLinear  : register(s0);     // 2x2 텍셀을 각각 비교한 뒤 결과를 섞는다
SamplerComparisonState gComparePoint   : register(s1);     // 텍셀 하나만 비교한다

cbuffer PerObject : register(b0)
{
    float4x4 gWorld;
    float4x4 gNormalMatrix;
    float4   gColor;
};
cbuffer PerFrame : register(b1)
{
    float4x4 gViewProj;
    float3   gLightDir;    float gPad0;
    float3   gLightColor;  float gPad1;
    float3   gAmbient;     float gPad2;
    float4x4 gLightViewProj;
    float    gBias; float gNormalOffset; int gPcf; int gShadowAmbient;
};

struct VSIn  { float3 pos : POSITION;    float3 normal : NORMAL; float2 uv : TEXCOORD; };
struct VSOut { float4 pos : SV_POSITION; float3 normal : NORMAL; float3 worldPos : TEXCOORD0; };

// 패스 1과 2가 같은 VS를 쓴다. b1에 묶인 gViewProj만 다르다 (광원 / 카메라)
VSOut VSMain(VSIn i)
{
    VSOut o;
    float4 world = mul(float4(i.pos, 1.0f), gWorld);
    o.pos = mul(world, gViewProj);
    o.worldPos = world.xyz;
    o.normal = normalize(mul(float4(i.normal, 0.0f), gNormalMatrix).xyz);
    return o;
}

// 1 = 빛을 받음, 0 = 그림자
float Lit(float3 worldPos, float3 N)
{
    // 화면의 점을 광원의 화면으로 옮긴다. 비교 위치를 법선 쪽으로 살짝 띄운다 (normal offset)
    float4 p = mul(float4(worldPos + N * gNormalOffset, 1.0f), gLightViewProj);
    // 직교 투영이라 w = 1. NDC(-1~1, 위가 +) → UV(0~1, 아래가 +)
    float2 uv = float2(p.x * 0.5f + 0.5f, 0.5f - p.y * 0.5f);
    float  depth = p.z - gBias;                                 // 살짝 광원 쪽으로 당긴다

    if (!gPcf) return gShadowMap.SampleCmpLevelZero(gComparePoint, uv, depth);

    // PCF: 주변 3x3에서 비교하고 "결과"를 평균한다. 깊이를 평균하면 안 된다
    const float texel = 1.0f / 1024.0f;
    float sum = 0.0f;
    [unroll] for (int y = -1; y <= 1; ++y)
        [unroll] for (int x = -1; x <= 1; ++x)
            sum += gShadowMap.SampleCmpLevelZero(gCompareLinear, uv + float2(x, y) * texel, depth);
    return sum / 9.0f;
}

float4 PSMain(VSOut i) : SV_TARGET
{
    float3 N = normalize(i.normal);
    float  diffuse = saturate(dot(N, -gLightDir));
    float  lit = Lit(i.worldPos, N);
    // 그림자는 직접광만 가린다. 앰비언트(간접광)는 그림자 속에도 있다
    float3 ambient = gShadowAmbient ? gAmbient * lit : gAmbient;
    return float4(gColor.rgb * (ambient + gLightColor * diffuse * lit), 1.0f);
}
