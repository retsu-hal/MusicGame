#include "common.hlsl"

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float2 p = In.TexCoord * 2.0 - 1.0; // 真ん中 0、端 1
    float d = length(p);

    float core = exp(-pow(d / 0.15, 2.0)); // 真ん中の明るい芯
    float glow = exp(-pow(d / 0.5, 2.0)) * 0.4; // まわりのにじみ

    outDiffuse.rgb = In.Diffuse.rgb;
    outDiffuse.a = saturate(core + glow) * In.Diffuse.a;
}