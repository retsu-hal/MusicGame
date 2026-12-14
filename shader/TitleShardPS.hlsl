#include "common.hlsl"

static const float EDGE = 0.04; // 縁の光の太さ(板の大きさ = 1)

// 線 a→b から点 p までの距離(三角の内側でプラス)
float EdgeDist(float2 p, float2 a, float2 b)
{
    float2 ab = b - a;
    float2 ap = p - a;
    return (ab.x * ap.y - ab.y * ap.x) / length(ab);
}

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float2 p = In.TexCoord;

	//---- 1. 三角の3つの角(板の中の位置。y は下が +)
    float2 a = float2(0.5, 0.05);
    float2 b = float2(0.95, 0.9);
    float2 c = float2(0.05, 0.9);

	//---- 2. 3本の辺までの距離。一番近い辺の距離を使う
    float d = min(EdgeDist(p, a, b), min(EdgeDist(p, b, c), EdgeDist(p, c, a)));

	//---- 3. 中(d > 0)はうっすら、辺の近くは明るく
    float inside = step(0.0, d) * 0.25;
    float edge = exp(-pow(d / EDGE, 2.0));

    outDiffuse.rgb = In.Diffuse.rgb;
    outDiffuse.a = saturate(inside + edge) * In.Diffuse.a;
}