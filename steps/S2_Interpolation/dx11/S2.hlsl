struct VSIn
{
    float3 pos   : POSITION;
    float3 color : COLOR;
};
struct VSOut
{
    float4 pos : SV_POSITION;
#ifdef FLAT
    nointerpolation float3 color : COLOR;   // [실험 N] 첫 번째 정점의 값을 그대로 쓴다
#else
    float3 color : COLOR;                   // 래스터라이저가 픽셀마다 섞어 준다
#endif
};

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.pos = float4(i.pos, 1.0f);
    o.color = i.color;                      // 정점의 색을 다음 단계로 넘기기만 한다
    return o;
}

float4 PSMain(VSOut i) : SV_TARGET
{
    return float4(i.color, 1.0f);           // 여기 도착한 색은 이미 섞인 값
}
