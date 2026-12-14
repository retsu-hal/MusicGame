#include "common.hlsl"

static const float RADIUS = 0.8; // 輪の半径(板の端 = 1.0)


void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float Thickness = Material.Emission.y; // 芯の太さ
    float GLOW = Material.Emission.z; // にじみの幅
    float TAIL = Material.Emission.w; // 尾の短さ
    
	//---- 1. 板の真ん中からの距離(真ん中 0、端 1)
    float2 p = In.TexCoord * 2.0 - 1.0;
    float d = length(p);

	//---- 2. 輪の形:細い芯 + うすいにじみ
    float core = exp(-pow((d - RADIUS) / Thickness, 2.0));
    float glow = exp(-pow((d -RADIUS) / GLOW, 2.0)) * 0.35;

	//---- 3. 角度を 0〜1 に(真上が 0、時計回りに増える)
    float a = atan2(p.x, -p.y); // 画面は下が +y なので、真上は p.y = -1
    float u = frac(a / 6.2831853); // -π〜π → 0〜1

	//---- 4. 光の頭は真上。そのすぐ後ろ(u が 1 に近い側)ほど明るい尾
    float tail = pow(u, TAIL);
    float base = Material.Emission.x; // 光の頭から遠い所の明るさ(C++ から)
    float light = base + tail * (1.0 - base);

	//---- 5. 色はマテリアルの色、アルファ = 明るさ(加算で描く)
    outDiffuse.rgb = In.Diffuse.rgb;
    outDiffuse.a = saturate((core + glow) * light) * In.Diffuse.a;
}