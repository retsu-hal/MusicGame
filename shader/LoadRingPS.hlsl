#include "common.hlsl"

static const float RADIUS = 0.65; // 基準の輪の半径(約 292px)
static const float BAR_GAP = 0.03; // 輪から棒が生えるまでのすき間
static const float AMP_MIN = 0.033; // 棒のいちばん短い長さ
static const float AMP_MAX = 0.22; // 棒がのびる最大
static const float SEG_N = 120.0; // 棒の本数
static const float ARC_R = 0.583; // 進み具合の円弧の半径(輪の少し内側)
static const float LINE_W = 0.009; // 輪の線の太さ
static const float ARC_W = 0.016; // 円弧の太さ

static const float3 PURPLE = float3(0.486, 0.424, 1.0); // #7C6CFF
static const float3 CYAN = float3(0.435, 0.890, 1.0); // #6FE3FF
static const float3 WHITE = float3(0.949, 0.941, 0.980); // #F2F0FA
static const float3 DARK = float3(0.059, 0.051, 0.125); // #0F0D20

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float t = Material.Emission.x; // 時間(秒)
    float prog = Material.Emission.y; // 進み具合 0〜1

    //---- 1. 中心からの距離 r と、角度 u(真上が 0、時計回りに 0→1)
    float2 p = In.TexCoord * 2.0 - 1.0;
    float r = length(p);
    float u = frac(atan2(p.x, -p.y) / 6.2831853);

    //---- 2. 何本目の棒か(0〜119)と、棒の中かどうか(1マスの真ん中 40% だけ塗る)
    float s = floor(u * SEG_N);
    float inSeg = step(abs(frac(u * SEG_N) - 0.5), 0.2);

    //---- 3. 棒の長さ:sin を2つ掛けて波っぽく。進むほど大きく揺れる
    float wave = (0.5 + 0.5 * sin(s * 0.9 + t * 4.0)) * (0.55 + 0.45 * sin(s * 0.31 - t * 2.3));
    float amp = AMP_MIN + AMP_MAX * wave * lerp(0.35, 1.0, prog);
    float bar = inSeg * step(RADIUS + BAR_GAP, r) * step(r, RADIUS + BAR_GAP + amp);
    float3 barColor = lerp(PURPLE, CYAN, smoothstep(0.07, 0.24, amp)); // 長い棒ほど水色

    //---- 4. 円弧:輪の内側の細い線。u が prog より手前だけ色を付ける
    float onArc = 1.0 - smoothstep(0.0, ARC_W, abs(r - ARC_R));
    float fill = (1.0 - smoothstep(prog - 0.002, prog + 0.002, u)) * step(0.001, prog);

    //---- 5. 下から順に重ねる。col = 色、a = 不透明さ、w = いま重ねる層の濃さ
    float3 col = DARK;
    float a = 0.0;
    float w;

    // 5-1. 内側の暗い円(数字を読みやすく)
    w = (1.0 - smoothstep(ARC_R, ARC_R + 0.04, r)) * 0.6;
    a = a + w * (1.0 - a);
    col = lerp(col, DARK, w / max(a, 0.0001));

    // 5-2. 円弧の下地(うすい白)
    w = onArc * 0.15;
    a = a + w * (1.0 - a);
    col = lerp(col, WHITE, w / max(a, 0.0001));

    // 5-3. 円弧の進んだところ(紫→水色のグラデ)
    w = onArc * fill;
    a = a + w * (1.0 - a);
    col = lerp(col, lerp(PURPLE, CYAN, u), w / max(a, 0.0001));

    // 5-4. 基準の輪
    w = (1.0 - smoothstep(0.0, LINE_W, abs(r - RADIUS))) * 0.85;
    a = a + w * (1.0 - a);
    col = lerp(col, CYAN, w / max(a, 0.0001));

    // 5-5. 波形の棒
    w = bar * 0.9;
    a = a + w * (1.0 - a);
    col = lerp(col, barColor, w / max(a, 0.0001));

    //---- 6. マテリアルの色をかける(SetColor / SetAlpha が効くように)
    outDiffuse = float4(col, a) * In.Diffuse;
}