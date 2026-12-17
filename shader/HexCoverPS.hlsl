#include "common.hlsl"

static const float S = 9.0; // 縦に並ぶ六角形の数(だいたい)
static const float ASPECT = 1920.0 / 1080.0; // 画面の横÷縦
static const float3 PURPLE = float3(0.486, 0.424, 1.0);
static const float3 CYAN = float3(0.435, 0.890, 1.0);
static const float3 TILE_A = float3(0.07, 0.06, 0.17); // タイルの暗いとき
static const float3 TILE_B = float3(0.11, 0.09, 0.26); // タイルの明るいとき

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float t = Material.Emission.x; // 時間(秒)
    float cover = Material.Emission.y; // 覆う進み具合 0→1
    float open = Material.Emission.z; // 開く進み具合 0→1

    //---- 1. 画面を六角形のマス目に分ける
    //  六角形のしきつめ = 「長方形のマス目A」と「半マスずらしたマス目B」の、近い方の中心
    float2 uv = In.TexCoord * float2(ASPECT, 1.0) * S;
    float2 r = float2(1.0, 1.732);
    float2 hh = r * 0.5;
    float2 a = uv - r * floor(uv / r) - hh;
    float2 b = (uv - hh) - r * floor((uv - hh) / r) - hh;
    float useB = step(dot(b, b), dot(a, a)); // B の中心の方が近ければ 1
    float2 gv = lerp(a, b, useB); // 一番近い六角形の中心からのずれ
    float2 id = uv - gv; // その六角形の中心(マスの番号の代わり)

    //---- 2. 中心からの「六角形の距離」(辺のところで 0.5)
    float2 q = abs(gv);
    float d = max(dot(q, normalize(float2(1.0, 1.732))), q.x);

    //---- 3. マスごとの出る遅れ:左ほど早く、少しだけバラつかせる
    float W = ASPECT * S;
    float rnd = frac(sin(id.x * 3.7 + id.y * 11.3) * 43758.5453);
    float delay = id.x / W * 0.8 + rnd * 0.2;

    //---- 4. 覆うとき 0→1 で大きく、開くとき同じ順番で 1→0 に縮む
    float lc = saturate((cover * 1.25 - delay) / 0.25);
    float lo = saturate((open * 1.25 - delay) / 0.25);
    float pop = smoothstep(0.0, 1.0, lc) * (1.0 - smoothstep(0.0, 1.0, lo));
    float size = 0.52 * pop; // 0.5 で隣とぴったり。少し大きくしてすき間を消す
    float show = step(0.001, pop); // 大きさ 0 のときは何も出さない

    float fill = (1.0 - smoothstep(size - 0.02, size, d)) * show;
    float rim = (1.0 - smoothstep(0.0, 0.035, abs(d - (size - 0.04)))) * show;

    //---- 5. 色:タイルの明暗がゆっくり流れる。出た直後だけ縁と中が光る
    float shim = 0.5 + 0.5 * sin(t * 2.2 - id.x * 0.45 + id.y * 0.3);
    float3 col = lerp(TILE_A, TILE_B, shim) + PURPLE * 0.12 * (1.0 - d * 2.0);
    float flash = 1.0 - smoothstep(0.0, 1.0, lc);
    col += lerp(PURPLE, CYAN, shim) * rim * (0.35 + 0.9 * flash);
    col += CYAN * fill * flash * 0.35;

    //---- 6. 六角形のある所だけ不透明。すき間は透けて下のシーンが見える
    outDiffuse = float4(col, max(fill, rim)) * In.Diffuse;
}