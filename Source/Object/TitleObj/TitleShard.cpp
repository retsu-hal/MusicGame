#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "Polygon2D.h"
#include "TitleShard.h"
#include <cmath>
#include <cstdlib>

// min 〜 max のランダムな数
static float RandRange(float min, float max)
{
	return min + (max - min) * ((float)rand() / RAND_MAX);
}

void TitleShard::Init()
{
	m_Plate = new Polygon2D();
	m_Plate->Init(0.0f, 0.0f, 1.0f, 1.0f, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Plate->SetPixelShader("shader\\TitleShardPS.cso");
	m_Plate->SetColor(XMFLOAT4(0.55f, 0.5f, 1.0f, 1.0f));	// 青紫

	//最初から何個か飛んでいる状態にしておく(真っ白なスタートにしない)
	for (int i = 0; i < 40; i++)
	{
		Spawn();
		m_Shard[i].time = RandRange(0.0f, m_Shard[i].life);	// 生まれてから少し経ったことに
	}
}

void TitleShard::Uninit()
{
	m_Plate->Uninit();
	delete m_Plate;
	m_Plate = nullptr;
}

void TitleShard::Spawn()
{
	for (int i = 0; i < MAX; i++)
	{
		if (m_Shard[i].active) { continue; }		// 使用中は飛ばす

		float a = RandRange(0.0f, XM_2PI);				// 円のまわりのどこか
		float r = RandRange(m_Param.spawnR, m_Param.spawnR + m_Param.spawnW);
		float speed = RandRange(m_Param.speedMin, m_Param.speedMax);

		m_Shard[i].active = true;
		m_Shard[i].x = m_Param.cx + cosf(a) * r;
		m_Shard[i].y = m_Param.cy + sinf(a) * r;
		m_Shard[i].vx = cosf(a) * speed;							// 中心から外向き
		m_Shard[i].vy = sinf(a) * speed;
		m_Shard[i].angle = RandRange(0.0f, XM_2PI);
		m_Shard[i].spin = RandRange(-1.5f, 1.5f);
		m_Shard[i].size = RandRange(m_Param.sizeMin, m_Param.sizeMax);
		m_Shard[i].time = 0.0f;
		m_Shard[i].life = RandRange(m_Param.lifeMin, m_Param.lifeMax);
		return;											// 1個生んだら終わり
	}
}

void TitleShard::Update()
{
	float dt = Manager::GetDeltaTime();

	//rate 個/秒 のペースで生む
	m_SpawnTimer += dt;
	float interval = 1.0f / m_Param.rate;
	while (m_SpawnTimer >= interval)
	{
		m_SpawnTimer -= interval;
		Spawn();
	}

	//動かす
	for (int i = 0; i < MAX; i++)
	{
		if (!m_Shard[i].active) { continue; }

		m_Shard[i].time += dt;
		if (m_Shard[i].time >= m_Shard[i].life)
		{
			m_Shard[i].active = false;		// 寿命が来たら空きにする(次の Spawn で再利用)
			continue;
		}
		m_Shard[i].x += m_Shard[i].vx * dt;
		m_Shard[i].y += m_Shard[i].vy * dt;
		m_Shard[i].angle += m_Shard[i].spin * dt;
	}
}

void TitleShard::Draw()
{
	if (m_Fade <= 0.0f) { return; }

	Renderer::SetAddEnable(true);
	for (int i = 0; i < MAX; i++)
	{
		if (!m_Shard[i].active) { continue; }

		//生まれてすぐはふわっと出て、最後の 4 割で消えていく
		float t = m_Shard[i].time / m_Shard[i].life;
		float a = 1.0f;
		if (t < 0.1f) { a = t / 0.1f; }
		if (t > 0.6f) { a = (1.0f - t) / 0.4f; }

		//原点を中心に置いて → 回して → 破片の位置へ(リングと同じやり方)
		m_Plate->SetRect(-m_Shard[i].size * 0.5f, -m_Shard[i].size * 0.5f, m_Shard[i].size, m_Shard[i].size);
		m_Plate->SetRotation(Vector3(0.0f, 0.0f, m_Shard[i].angle));
		m_Plate->SetPosition(Vector3(m_Shard[i].x, m_Shard[i].y, 0.0f));
		m_Plate->SetAlpha(m_Param.alpha * a * m_Fade);
		m_Plate->Draw();
	}
	Renderer::SetAddEnable(false);
}

void TitleShard::DebugDraw()
{
	ImGui::PushID(this);
	if (ImGui::CollapsingHeader("三角の破片"))
	{
		int count = 0;
		for (int i = 0; i < MAX; i++)
		{
			if (m_Shard[i].active) { count++; }
		}
		ImGui::Text("今出ている数  %d / %d", count, MAX);
		ImGui::SliderFloat("生まれる半径", &m_Param.spawnR, 0.0f, 500.0f, "%.0f");
		ImGui::SliderFloat("帯の幅", &m_Param.spawnW, 0.0f, 300.0f, "%.0f");
		ImGui::SliderFloat("1秒の数", &m_Param.rate, 0.0f, 60.0f, "%.1f");
		ImGui::DragFloatRange2("速さ", &m_Param.speedMin, &m_Param.speedMax, 1.0f, 0.0f, 500.0f);
		ImGui::DragFloatRange2("大きさ", &m_Param.sizeMin, &m_Param.sizeMax, 1.0f, 1.0f, 200.0f);
		ImGui::DragFloatRange2("寿命", &m_Param.lifeMin, &m_Param.lifeMax, 0.1f, 0.5f, 20.0f);
		ImGui::SliderFloat("明るさ", &m_Param.alpha, 0.0f, 1.0f, "%.2f");
		if (ImGui::Button("初期値に戻す"))
		{
			m_Param = ShardParam();
		}
	}
	ImGui::PopID();
}