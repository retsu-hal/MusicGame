#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "ShaderManager.h"
#include "Settings.h"
#include "Lane.h"
#include "ShardEffect.h"
#include <algorithm>
#include <cmath>

static constexpr float SPEED_RATE = 0.35f;     // ノーツの速さに掛ける(遠くの物はゆっくり見せる)★
static constexpr float SPAWN_Z_MIN = 4800.0f;  // 生まれる奥行き ★
static constexpr float SPAWN_Z_MAX = 5600.0f;
static constexpr float DESPAWN_Z = -300.0f;    // ここより手前に来たら奥へ戻す
static constexpr float FADE_IN = 1500.0f;      // 奥でじわっと出てくる距離
static constexpr float FADE_OUT = 400.0f;      // 手前で消えていく距離

// 色(紫×水色。Lane のネオンと同じ色)
static const XMFLOAT3 COLOR_DARK = { 0.04f, 0.03f, 0.08f };
static const XMFLOAT3 COLOR_PURPLE = { 0.75f, 0.35f, 1.0f };
static const XMFLOAT3 COLOR_CYAN = { 0.43f, 0.88f, 1.0f };

// a と b の間を t(0〜1)で混ぜる
static XMFLOAT3 Mix(const XMFLOAT3& a, const XMFLOAT3& b, float t)
{
    return XMFLOAT3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
}

float ShardEffect::Rand(float min, float max)
{
    std::uniform_real_distribution<float> dist(min, max);
    return dist(m_Rand);
}

// 細長い八面体を、少しいびつにした形を作る
void ShardEffect::CreateMesh(int index)
{
    // 1. 6 個の点:上・下・まわりの 4 つ(大きさはだいたい半径 1)
    XMFLOAT3 p[6];
    p[0] = XMFLOAT3(Rand(-0.2f, 0.2f), Rand(1.3f, 1.9f), Rand(-0.2f, 0.2f));  // 上(長めにして結晶っぽく)
    p[1] = XMFLOAT3(Rand(-0.2f, 0.2f), -Rand(1.0f, 1.5f), Rand(-0.2f, 0.2f)); // 下
    for (int i = 0; i < 4; i++)
    {
        float angle = XM_PIDIV2 * i + Rand(-0.3f, 0.3f);
        float r = Rand(0.6f, 1.0f);
        p[2 + i] = XMFLOAT3(cosf(angle) * r, Rand(-0.25f, 0.25f), sinf(angle) * r);
    }

    // 2. 8 枚の面(上の 4 枚と下の 4 枚)。番号は p の何番目か
    const int FACE[8][3] = {
        { 0, 2, 3 },{ 0, 3, 4 },{ 0, 4, 5 },{ 0, 5, 2 },
        { 1, 3, 2 },{ 1, 4, 3 },{ 1, 5, 4 },{ 1, 2, 5 },
    };

    // 光が来る向き(左上の手前から)。本物のライトじゃなく、面の色を決めるのに使うだけ
    XMVECTOR light = XMVector3Normalize(XMVectorSet(-0.4f, 0.8f, -0.5f, 0.0f));
    float tone = Rand(0.0f, 1.0f); // 形ごとの色味のちがい

    VERTEX_3D vertex[VERTEX_PER_MESH];
    for (int f = 0; f < 8; f++)
    {
        XMVECTOR a = XMLoadFloat3(&p[FACE[f][0]]);
        XMVECTOR b = XMLoadFloat3(&p[FACE[f][1]]);
        XMVECTOR c = XMLoadFloat3(&p[FACE[f][2]]);

        // 面の向き(法線)。外を向いていなければ、b と c を入れ替えて並びを逆にする
        // → 外から見て時計回りになるので、裏面カリングで消えない
        XMVECTOR n = XMVector3Normalize(XMVector3Cross(b - a, c - a));
        XMVECTOR center = (a + b + c) / 3.0f; // 形の真ん中は原点なので、これが「外向き」
        if (XMVectorGetX(XMVector3Dot(n, center)) < 0.0f)
        {
            std::swap(b, c);
            n = -n;
        }

        // 光が当たる面ほど明るい色に
        float k = std::max(0.0f, XMVectorGetX(XMVector3Dot(n, light)));
        XMFLOAT3 dark = Mix(COLOR_DARK, COLOR_PURPLE, 0.25f + 0.3f * tone);
        XMFLOAT3 lit = Mix(COLOR_PURPLE, COLOR_CYAN, 0.35f * tone);
        XMFLOAT3 color = Mix(dark, lit, 0.15f + 0.75f * k);

        XMVECTOR pos[3] = { a, b, c };
        for (int i = 0; i < 3; i++)
        {
            VERTEX_3D& v = vertex[f * 3 + i];
            XMStoreFloat3(&v.Position, pos[i]);
            XMStoreFloat3(&v.Normal, n);
            v.Diffuse = XMFLOAT4(color.x, color.y, color.z, 1.0f);
            v.TexCoord = XMFLOAT2(0.0f, 0.0f);
        }
    }

    // 頂点バッファ生成
    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * VERTEX_PER_MESH;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = vertex;

    Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_MeshBuffer[index]);
}

// 破片を置き直す。first = true のときは最初なので、奥行きをばらばらに散らす
void ShardEffect::Spawn(Shard& s, bool first)
{
    const float half = LANE_COUNT * Layout::laneWidth * 0.5f; // レーンの半分の幅

    // レーンにかぶらないように、左右どちらかの外側へ
    float side = 1.0f;
    if (Rand(0.0f, 1.0f) < 0.5f)
        side = -1.0f;
    s.pos.x = side * Rand(half + 400.0f, half + 1800.0f);
    s.pos.y = Rand(200.0f, 1700.0f);
    if (first)
        s.pos.z = Rand(200.0f, SPAWN_Z_MAX);
    else
        s.pos.z = Rand(SPAWN_Z_MIN, SPAWN_Z_MAX);

    s.rot = XMFLOAT3(Rand(0.0f, XM_2PI), Rand(0.0f, XM_2PI), Rand(0.0f, XM_2PI));
    s.spin = XMFLOAT3(Rand(-0.35f, 0.35f), Rand(-0.35f, 0.35f), Rand(-0.2f, 0.2f));
    s.size = Rand(260.0f, 620.0f);
    s.mesh = (int)Rand(0.0f, (float)MESH_COUNT - 0.001f);
}

void ShardEffect::Init()
{
    m_Layer = 1; // CAMERA(レイヤー0)が 3D の行列を入れた後に描く

    // 並べ替え用。うんと奥に置いたことにして、Lane より先に描かれるようにする(描く位置には使わない)
    m_Position = Vector3(0.0f, 0.0f, Z_FAR * 3.0f);

    for (int i = 0; i < MESH_COUNT; i++)
        CreateMesh(i);

    m_Shader = ShaderManager::Load("shader\\unlitTextureVS.cso", "shader\\unlitTexturePS.cso");

    m_Shards.resize(SHARD_COUNT);
    for (Shard& s : m_Shards)
        Spawn(s, true);
}

void ShardEffect::Uninit()
{
    for (ID3D11Buffer* buffer : m_MeshBuffer)
    {
        if (buffer)
            buffer->Release();
    }

    GameObject::Uninit();
}

void ShardEffect::Update()
{
    const float dt = Manager::GetDeltaTime();
    const float speed = Settings::noteSpeed * SPEED_RATE;

    for (Shard& s : m_Shards)
    {
        // 手前へ流す・回す
        s.pos.z -= speed * dt;
        s.rot.x += s.spin.x * dt;
        s.rot.y += s.spin.y * dt;
        s.rot.z += s.spin.z * dt;

        if (s.pos.z < DESPAWN_Z)
            Spawn(s, false);
    }

    // 奥から順に描くので、遠い順に並べておく(手前の破片が奥の破片を隠すように)
    std::sort(m_Shards.begin(), m_Shards.end(),
              [](const Shard& a, const Shard& b)
              { return a.pos.z > b.pos.z; });
}

void ShardEffect::Draw()
{
    m_Shader->Set();
    Renderer::SetDepthEnable(false); // 前後は描く順番で決める

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); // 三角形をばらばらに

    MATERIAL material{};
    material.TextureEnable = false; // 頂点の色だけで描く

    for (const Shard& s : m_Shards)
    {
        // 奥ではじわっと出て、手前では消える
        float fadeIn = std::clamp((SPAWN_Z_MAX - s.pos.z) / FADE_IN, 0.0f, 1.0f);
        float fadeOut = std::clamp((s.pos.z - DESPAWN_Z) / FADE_OUT, 0.0f, 1.0f);

        // マトリックス設定
        XMMATRIX ScaleMatrix = XMMatrixScaling(s.size, s.size, s.size);
        XMMATRIX RotMatrix = XMMatrixRotationRollPitchYaw(s.rot.x, s.rot.y, s.rot.z);
        XMMATRIX TransMatrix = XMMatrixTranslation(s.pos.x, s.pos.y, s.pos.z);
        Renderer::SetWorldMatrix(ScaleMatrix * RotMatrix * TransMatrix);

        // マテリアル設定(色は頂点にあるので白。アルファでフェード)
        material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, fadeIn * fadeOut);
        Renderer::SetMaterial(material);

        // 描画
        Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_MeshBuffer[s.mesh], &stride, &offset);
        Renderer::GetDeviceContext()->Draw(VERTEX_PER_MESH, 0);
    }

    Renderer::SetDepthEnable(true);
}