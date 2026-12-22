#pragma pack_matrix(row_major)

cbuffer PerObject : register(b0)
{
    float4x4 gWorldViewProj;
    float4x4 gNormalMatrix;
    float4   gColor;
};

struct VSIn  { float3 pos : POSITION;    float3 normal : NORMAL; float2 uv : TEXCOORD; };
struct VSOut { float4 pos : SV_POSITION; float3 normal : NORMAL; float2 uv : TEXCOORD; };

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.pos = mul(float4(i.pos, 1.0f), gWorldViewProj);
    o.normal = mul(float4(i.normal, 0.0f), gNormalMatrix).xyz;
    o.uv = i.uv;
    return o;
}

float4 PSMain(VSOut i) : SV_TARGET
{
    if (gColor.w > 0.5f)                                   // [실험 B] 법선 확인: x → 빨강, y → 초록, z → 파랑
        return float4(normalize(i.normal) * 0.5f + 0.5f, 1.0f);
    // 조명이 아직 없으니 체커 무늬로 모양과 UV를 확인한다
    float2 cell = floor(i.uv * 4.0f);
    float checker = frac((cell.x + cell.y) * 0.5f) < 0.25f ? 1.0f : 0.6f;
    return float4(gColor.rgb * checker, 1.0f);
}
