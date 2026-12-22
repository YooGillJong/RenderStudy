// 정점마다 1번. 행렬이 없으므로 위치를 그대로 내보낸다.
// w = 1이라 ÷w를 해도 값이 그대로다 → 입력한 좌표가 곧 NDC.
float4 VSMain(float3 pos : POSITION) : SV_POSITION
{
    return float4(pos, 1.0f);
}

// 삼각형이 덮은 픽셀마다 1번. 항상 같은 색.
float4 PSMain() : SV_TARGET
{
    return float4(1.0f, 0.25f, 0.2f, 1.0f);
}
