#pragma pack_matrix(row_major)

cbuffer PerObject : register(b0) { float4x4 gWorldViewProj; };
Texture2D    gTexture : register(t0);
SamplerState gSampler : register(s0);

struct VSIn  { float3 pos : POSITION;    float2 uv : TEXCOORD; };
struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD; };

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.pos = mul(float4(i.pos, 1.0f), gWorldViewProj);
    o.uv = i.uv;
    return o;
}

// 셰이더는 S7과 똑같이 Sample 한 줄이다. 옆 픽셀과의 uv 차이(ddx, ddy)를 재고
// 밉 레벨을 고르고 섞는 일은 전부 샘플러 하드웨어가 한다.
float4 PSMain(VSOut i) : SV_TARGET { return float4(gTexture.Sample(gSampler, i.uv).rgb, 1.0f); }
