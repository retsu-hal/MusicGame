#pragma once
#include "GameObject.h"
#include <vector>
#include <random>

struct ShaderSet;

// 背景の破片1個ぶん
struct Shard
{
    XMFLOAT3 pos;  // 真ん中の位置(世界座標)
    XMFLOAT3 rot;  // 今の回転(ラジアン)
    XMFLOAT3 spin; // 1 秒あたりの回転
    float size;    // 大きさ(半径)
    int mesh;      // どの形を使うか
};

class ShardEffect : public GameObject
{
private:
    static constexpr int MESH_COUNT = 3;       // 形の種類
    static constexpr int SHARD_COUNT = 14;     // 破片の数 
    static constexpr int VERTEX_PER_MESH = 24; // 8 面 × 3 頂点

    ID3D11Buffer* m_MeshBuffer[MESH_COUNT] = {}; // 形ごとの頂点バッファ
    const ShaderSet* m_Shader = nullptr;
    std::vector<Shard> m_Shards;
    std::mt19937 m_Rand{ 12345 }; // 乱数(毎回同じ並びになるように種を固定)

    float Rand(float min, float max);
    void CreateMesh(int index);
    void Spawn(Shard& shard, bool first);

public:
    void Init() override;
    void Uninit() override;
    void Update() override;
    void Draw() override;
};