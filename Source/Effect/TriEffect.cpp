#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "ShaderManager.h"
#include "TextureManager.h"
#include "Settings.h"
#include "Camera.h"
#include "Lane.h"
#include "TriEffect.h"
#include <algorithm>
#include <cmath>

static constexpr float SPEED_RATE = 1.1f;     // ノーツの速さに掛ける(少し速く見せる)★
static constexpr float SPAWN_Z_MIN = 3800.0f; // 生まれる奥行き
static constexpr float SPAWN_Z_MAX = 4400.0f;
static constexpr float DESPAWN_Z = -450.0f;   // ここより手前に来たら奥へ戻す
static constexpr float STREAK_TIME = 0.25f;   // 筋の長さ = 何秒ぶん進んだ長さか ★
static constexpr float STREAK_WIDTH = 3.0f;   // 筋の太さ ★

static const XMFLOAT3 COLOR_WHITE = {0.92f, 0.92f, 1.0f};
static const XMFLOAT3 COLOR_CYAN = {0.43f, 0.88f, 1.0f};

float TriEffect::Rand(float min, float max)
{
    std::uniform_real_distribution<float> dist(min, max);
    return dist(m_Rand);
}

void TriEffect::Spawn(TriParticle &p, bool first)
{
    const float half = LANE_COUNT * Layout::laneWidth * 0.5f;

    float side = 1.0f;
    if (Rand(0.0f, 1.0f) < 0.5f)
        side = -1.0f;
    p.pos.x = side * Rand(half + 120.0f, 3200.0f);
    p.pos.y = Rand(0.0f, 1300.0f);
    if (first)
        p.pos.z = Rand(0.0f, SPAWN_Z_MAX);
    else
        p.pos.z = Rand(SPAWN_Z_MIN, SPAWN_Z_MAX);

    p.size = Rand(44.0f, 100.0f);
    p.tilt = Rand(-0.4f, 0.4f);
    p.hasTri = Rand(0.0f, 1.0f) < 0.6f; // 4 割は筋だけ
    p.cyan = Rand(0.0f, 1.0f) < 0.3f;   // 3 割は水色
}

void TriEffect::Init()
{
    m_Layer = 1;
    // 並べ替え用。破片(Z_FAR * 3)よりは手前、Lane よりは奥 → 破片の後、レーンの前に描かれる
    m_Position = Vector3(0.0f, 0.0f, Z_FAR * 2.0f);

    // ----- 三角用の板:原点が真ん中の 1×1(Lane と同じ並び) -----
    VERTEX_3D vertex[4];
    {
        vertex[0].Position = XMFLOAT3(-0.5f, 0.5f, 0.0f); // 左上
        vertex[1].Position = XMFLOAT3(0.5f, 0.5f, 0.0f);  // 右上
        vertex[2].Position = XMFLOAT3(-0.5f, -0.5f, 0.0f); // 左下
        vertex[3].Position = XMFLOAT3(0.5f, -0.5f, 0.0f);  // 右下
        vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);
        vertex[1].TexCoord = XMFLOAT2(1.0f, 0.0f);
        vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);
        vertex[3].TexCoord = XMFLOAT2(1.0f, 1.0f);
        for (VERTEX_3D &v : vertex)
        {
            v.Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
            v.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        }
    }

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = vertex;
    Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_vertexBuffer);

    // ----- 筋用の板:x が -1(しっぽ)〜 0(頭)。しっぽは透明 -----
    // 頭を原点にしておくと、三角と同じ位置に置くだけで、筋が後ろに伸びる
    {
        vertex[0].Position = XMFLOAT3(-1.0f, 0.5f, 0.0f); // しっぽ上
        vertex[1].Position = XMFLOAT3(0.0f, 0.5f, 0.0f);  // 頭上
        vertex[2].Position = XMFLOAT3(-1.0f, -0.5f, 0.0f); // しっぽ下
        vertex[3].Position = XMFLOAT3(0.0f, -0.5f, 0.0f);  // 頭下
        vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 0.0f);
        vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 0.0f);
        vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    }
    Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_StreakBuffer); // bd と sd はそのまま使い回せる

    m_Shader = ShaderManager::Load("shader\\unlitTextureVS.cso", "shader\\unlitTexturePS.cso");
    m_TriTex = TextureManager::Load(L"asset\\texture\\02_Play\\effect\\tri_outline.png");

    m_List.resize(COUNT);
    for (TriParticle &p : m_List)
        Spawn(p, true);
}

void TriEffect::Uninit()
{
    m_vertexBuffer->Release();
    m_StreakBuffer->Release();

    GameObject::Uninit();
}

void TriEffect::Update()
{
    const float dt = Manager::GetDeltaTime();
    const float speed = Settings::noteSpeed * SPEED_RATE;

    for (TriParticle &p : m_List)
    {
        p.pos.z -= speed * dt;
        if (p.pos.z < DESPAWN_Z)
            Spawn(p, false);
    }
}

void TriEffect::Draw()
{
    CAMERA *camera = Manager::GetGameObject<CAMERA>();
    if (!camera)
        return;
    const Vector3 eye = camera->GetPosition();

    Renderer::ClearDepth(); // ShardEffect をオフにしても描けるように、こっちでも消しておく
    camera->Draw();

    const float streakZ = Settings::noteSpeed * SPEED_RATE * STREAK_TIME; // 筋が奥行きで何ぶんか

    m_Shader->Set();
    Renderer::SetDepthEnable(false);
    Renderer::SetAddEnable(true); // 加算なので、描く順番は気にしなくていい
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    MATERIAL material{};

    for (const TriParticle &p : m_List)
    {
        // カメラからの奥行き。近すぎる(後ろにいる)ものは描かない
        float depth = p.pos.z - eye.z;
        if (depth < 20.0f)
            continue;

        float fadeIn = std::clamp((SPAWN_Z_MAX - p.pos.z) / 1200.0f, 0.0f, 1.0f);
        float fadeOut = std::clamp((p.pos.z - DESPAWN_Z) / 300.0f, 0.0f, 1.0f);
        float alpha = fadeIn * fadeOut;

        // 画面の中で進む向き:カメラの真正面(消失点)から、外へ向かって広がる
        float dx = p.pos.x - eye.x;
        float dy = p.pos.y - eye.y;
        float r = sqrtf(dx * dx + dy * dy); // カメラの正面の線からの距離
        float angle = atan2f(dy, dx);

        // 筋の長さ:奥行き streakZ ぶんの線を、この奥行きに立てた板の長さに直したもの
        float length = r * streakZ / (depth + streakZ);

        XMFLOAT3 c = COLOR_WHITE;
        if (p.cyan)
            c = COLOR_CYAN;
        XMMATRIX TransMatrix = XMMatrixTranslation(p.pos.x, p.pos.y, p.pos.z);

        // ----- 1. 筋(画像なし。頂点のアルファでグラデ) -----
        material.TextureEnable = false;
        material.Diffuse = XMFLOAT4(c.x, c.y, c.z, 0.8f * alpha);
        Renderer::SetMaterial(material);
        Renderer::SetWorldMatrix(XMMatrixScaling(length, STREAK_WIDTH, 1.0f) * XMMatrixRotationZ(angle) * TransMatrix);

        Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_StreakBuffer, &stride, &offset);
        Renderer::GetDeviceContext()->Draw(4, 0);

        // ----- 2. 三角(画像の先が右向きなので、進む向きに回す) -----
        if (!p.hasTri)
            continue;

        material.TextureEnable = true;
        material.Diffuse = XMFLOAT4(c.x, c.y, c.z, alpha);
        Renderer::SetMaterial(material);
        Renderer::SetWorldMatrix(XMMatrixScaling(p.size, p.size, 1.0f) * XMMatrixRotationZ(angle + p.tilt) * TransMatrix);

        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_TriTex);
        Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_vertexBuffer, &stride, &offset);
        Renderer::GetDeviceContext()->Draw(4, 0);
    }

    Renderer::SetAddEnable(false);
    Renderer::SetDepthEnable(true);
}
