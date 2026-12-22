#pragma pack_matrix(row_major)

cbuffer PerObject : register(b0)
{
    float4x4 gWorldViewProj;
};

struct VSIn  { float3 pos : POSITION;    float3 color : COLOR; };
struct VSOut { float4 pos : SV_POSITION; float3 color : COLOR; };

VSOut VSMain(VSIn i)
{
    VSOut o;
    // Local → World → View → Clip을 한 번에. 결과의 w에는 카메라까지의 깊이가 들어 있다.
    // ÷w는 하지 않는다. 클리핑 다음에 래스터라이저가 한다.
    o.pos = mul(float4(i.pos, 1.0f), gWorldViewProj);
    o.color = i.color;
    return o;
}

float4 PSMain(VSOut i) : SV_TARGET { return float4(i.color, 1.0f); }
