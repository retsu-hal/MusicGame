#pragma once
#include "GameObject.h"
#include <vector>
#include <random>

struct ShaderSet;

// 三角と筋 1 個ぶん
struct TriParticle
{
    XMFLOAT3 pos; // 位置(世界座標)
    float size;   // 三角の大きさ
    float tilt;   // 三角を少し傾ける角度(ラジアン)
    bool hasTri;  // false なら筋だけ
    bool cyan;    // true なら水色、false なら白
};

// B2 三角の筋。白抜きの三角が、光の筋を引きながら奥から飛んでくる。レイヤー1(レーンより奥)
class TriEffect : public GameObject
{
private:
    static constexpr int COUNT = 70; // 数 ★

    ID3D11Buffer *m_StreakBuffer = nullptr;     // 筋の板(頭が濃くて、しっぽが透明)
    ID3D11ShaderResourceView *m_TriTex = nullptr; // 三角の枠の画像
    const ShaderSet *m_Shader = nullptr;
    std::vector<TriParticle> m_List;
    std::mt19937 m_Rand{777};

    float Rand(float min, float max);
    void Spawn(TriParticle &p, bool first);

public:
    void Init() override;
    void Uninit() override;
    void Update() override;
    void Draw() override;
};
