// LaneFloorPS.hlsl  床(lane.png × 5レーン)と押したレーンの光を、板1枚で描く
#include "common.hlsl"

Texture2D    g_Texture      : register(t0);
SamplerState g_SamplerState : register(s0);

// Material の使い方(使ってない欄を借りる。LaneLinePS と同じやり方)
//  Diffuse      : 床の色と不透明度
//  Ambient.xyzw : レーン 0〜3 の光の強さ(0〜1)
//  Specular.x   : レーン 4 の光の強さ
//  Emission.rgb : 光の色   Emission.a : 光の一番濃いときの不透明度
void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    const float LANE_COUNT = 5.0; // C++ の LANE_COUNT とは別。レーン数を変えたらここも直す

    // 横の位置(0〜1)を 0〜5 にする。整数部分 = 何番目のレーンか、小数部分 = レーンの中の位置
    float pos  = In.TexCoord.x * LANE_COUNT;
    int   lane = min((int)pos, 4);
    float2 uv  = float2(frac(pos), In.TexCoord.y);

    // 床。frac で境目の uv が 1→0 に飛ぶので、ぼかし具合(ミップ)は飛ぶ前の uv で決める
    float2 uvScaled = In.TexCoord * float2(LANE_COUNT, 1.0);
    float4 floorCol = g_Texture.SampleGrad(g_SamplerState, uv, ddx(uvScaled), ddy(uvScaled)) * In.Diffuse;

    // このレーンの光
    float glows[5] = { Material.Ambient.x, Material.Ambient.y, Material.Ambient.z, Material.Ambient.w, Material.Specular.x };
    float  glowA   = Material.Emission.a * glows[lane];
    float3 glowCol = Material.Emission.rgb;

    // 「床を描いて、その上に光を半透明で重ねる」を 1 ピクセルの中でやる
    float  outA   = glowA + floorCol.a * (1.0 - glowA);
    float3 outRGB = (glowCol * glowA + floorCol.rgb * floorCol.a * (1.0 - glowA)) / max(outA, 0.0001);

    outDiffuse = float4(outRGB, outA);
}
