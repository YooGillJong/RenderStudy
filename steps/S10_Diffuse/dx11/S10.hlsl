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
    float3   gLightDir;    float gPad0;
    float3   gLightColor;  float gPad1;
    float3   gAmbient;     float gPad2;
    int      gShowNormals; int gSkipNormalize; int2 gPad3;
};

struct VSIn  { float3 pos : POSITION;    float3 normal : NORMAL; float2 uv : TEXCOORD; };
struct VSOut { float4 pos : SV_POSITION; float3 normal : NORMAL; };

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.pos = mul(mul(float4(i.pos, 1.0f), gWorld), gViewProj);
    // 방향이므로 w = 0: 이동은 적용되지 않는다. 결과는 월드 공간의 법선
    o.normal = normalize(mul(float4(i.normal, 0.0f), gNormalMatrix).xyz);
    return o;
}

float4 PSMain(VSOut i) : SV_TARGET
{
    // 길이 1인 벡터 둘을 섞으면 길이가 1보다 짧아진다 → 다시 정규화
    float3 N = gSkipNormalize ? i.normal : normalize(i.normal);
    if (gShowNormals) return float4(N * 0.5f + 0.5f, 1.0f);

    float3 L = -gLightDir;                                     // 표면에서 광원으로 가는 방향
    float  diffuse = saturate(dot(N, L));                      // cos(입사각). 뒤에서 오는 빛은 0
    return float4(gColor.rgb * (gAmbient + gLightColor * diffuse), 1.0f);
}
