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
};

struct VSIn  { float3 pos : POSITION;    float3 normal : NORMAL; float2 uv : TEXCOORD; };
struct VSOut { float4 pos : SV_POSITION; float3 normal : NORMAL; };

// 패스 1과 2가 같은 VS를 쓴다. b1에 묶인 gViewProj만 다르다 (광원 / 카메라)
VSOut VSMain(VSIn i)
{
    VSOut o;
    o.pos = mul(mul(float4(i.pos, 1.0f), gWorld), gViewProj);
    o.normal = normalize(mul(float4(i.normal, 0.0f), gNormalMatrix).xyz);
    return o;
}

float4 PSMain(VSOut i) : SV_TARGET
{
    float diffuse = saturate(dot(normalize(i.normal), -gLightDir));
    return float4(gColor.rgb * (gAmbient + gLightColor * diffuse), 1.0f);
}

// ---------------------------------------------------------------- 그림자 맵 확인용 화면
Texture2D<float> gShadowMap : register(t0);

struct ScreenOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD; };

// 정점 버퍼 없이 번호(0, 1, 2)만으로 화면을 덮는 큰 삼각형을 만든다
ScreenOut ScreenVS(uint id : SV_VertexID)
{
    ScreenOut o;
    o.uv = float2(id == 1 ? 2.0f : 0.0f, id == 2 ? 2.0f : 0.0f);
    o.pos = float4(o.uv.x * 2.0f - 1.0f, 1.0f - o.uv.y * 2.0f, 0.0f, 1.0f);
    return o;
}
float4 ScreenPS(ScreenOut i) : SV_TARGET
{
    float d = gShadowMap.Load(int3(int2(i.uv * 1024.0f), 0));   // 샘플러 없이 텍셀 하나를 읽는다
    return float4(d, d, d, 1.0f);                                // 가까울수록 어둡다
}
