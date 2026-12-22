// C++의 Mat4는 행 우선으로 저장된다. HLSL도 행 우선으로 읽게 하면 전치가 필요 없다.
#pragma pack_matrix(row_major)

cbuffer PerObject : register(b0)      // b0 = VSSetConstantBuffers의 0번 슬롯
{
    float4x4 gTransform;              // 이번 Draw의 모든 정점이 같은 값을 읽는다
};

struct VSIn  { float3 pos : POSITION;    float3 color : COLOR; };
struct VSOut { float4 pos : SV_POSITION; float3 color : COLOR; };

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.pos = mul(float4(i.pos, 1.0f), gTransform);   // 행 벡터 x 행렬. w = 1이라 이동이 적용된다
    o.color = i.color;
    return o;
}

float4 PSMain(VSOut i) : SV_TARGET { return float4(i.color, 1.0f); }
