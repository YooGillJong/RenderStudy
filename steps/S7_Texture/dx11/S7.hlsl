#pragma pack_matrix(row_major)

cbuffer PerObject : register(b0) { float4x4 gWorldViewProj; };

Texture2D    gTexture : register(t0);     // 무엇을 읽을지 (SRV)
SamplerState gSampler : register(s0);     // 어떻게 읽을지 (필터, 주소 모드)

struct VSIn { float3 pos : POSITION; float2 uv : TEXCOORD; };
struct VSOut
{
    float4 pos : SV_POSITION;
#ifdef AFFINE
    noperspective float2 uv : TEXCOORD;   // [실험 P] 화면 공간에서 그냥 직선으로 보간
#else
    float2 uv : TEXCOORD;                 // 기본값(linear)은 원근 보정을 한다
#endif
};

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.pos = mul(float4(i.pos, 1.0f), gWorldViewProj);
    o.uv = i.uv;
    return o;
}

float4 PSMain(VSOut i) : SV_TARGET
{
    return float4(gTexture.Sample(gSampler, i.uv).rgb, 1.0f);
}
