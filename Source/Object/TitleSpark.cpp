#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "Polygon2D.h"
#include "TitleSpark.h"
#include <cmath>
#include <cstdlib>

static float RandRange(float min, float max)
{
	return min + (max - min) * ((float)rand() / RAND_MAX);
}

void TitleSpark::Init()
{
	m_Plate = new Polygon2D();
	m_Plate->Init(0.0f, 0.0f, 1.0f, 1.0f, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Plate->SetPixelShader("shader\\TitleSparkPS.cso");
	m_Plate->SetColor(XMFLOAT4(0.6f, 0.8f, 1.0f, 1.0f));	// 少し水色寄り

	for (int i = 0; i < COUNT; i++)
	{
		Reset(m_Spark[i]);
		m_Spark[i].time = RandRange(0.0f, m_Spark[i].life);	// 最初からバラバラの年齢に
	}
}

void TitleSpark::Uninit()
{
	m_Plate->Uninit();
	delete m_Plate;
	m_Plate = nullptr;
}

void TitleSpark::Reset(Spark& s)
{
	const SparkParam& p = m_Param;

	//nearRate の確率で円のまわり、それ以外は画面のどこか
	if (RandRange(0.0f, 1.0f) < p.nearRate)
	{
		float a = RandRange(0.0f, XM_2PI);
		float r = RandRange(p.nearMin, p.nearMax);
		s.x = p.cx + cosf(a) * r;
		s.y = p.cy + sinf(a) * r;
	}
	else
	{
		s.x = RandRange(0.0f, SCREEN_WIDTH);
		s.y = RandRange(0.0f, SCREEN_HEIGHT);
	}

	//漂う向きはバラバラ
	float a = RandRange(0.0f, XM_2PI);
	float speed = RandRange(0.3f, 1.0f) * p.drift;
	s.vx = cosf(a) * speed;
	s.vy = sinf(a) * speed;

	s.size = RandRange(p.sizeMin, p.sizeMax);
	s.time = 0.0f;
	s.life = RandRange(p.lifeMin, p.lifeMax);
	s.blink = RandRange(2.0f, 6.0f);
	s.phase = RandRange(0.0f, XM_2PI);
}

void TitleSpark::Update()
{
	float dt = Manager::GetDeltaTime();
	for (int i = 0; i < COUNT; i++)
	{
		Spark& s = m_Spark[i];
		s.time += dt;
		if (s.time >= s.life)
		{
			Reset(s);		// 寿命が来たら、別の場所で生まれ直す(数はいつも COUNT 個)
			continue;
		}
		s.x += s.vx * dt;
		s.y += s.vy * dt;
	}
}

void TitleSpark::Draw()
{
	if (m_Fade <= 0.0f) { return; }

	Renderer::SetAddEnable(true);
	for (int i = 0; i < COUNT; i++)
	{
		const Spark& s = m_Spark[i];

		//寿命の最初と最後でふわっと出入り(sin の山 1 つ)
		float life = sinf(s.time / s.life * XM_PI);

		//チカチカ:0.4〜1.0 の間でゆらす
		float blink = 0.7f + 0.3f * sinf(s.time * s.blink + s.phase);

		m_Plate->SetRect(s.x - s.size * 0.5f, s.y - s.size * 0.5f, s.size, s.size);
		m_Plate->SetAlpha(m_Param.alpha * life * blink * m_Fade);
		m_Plate->Draw();
	}
	Renderer::SetAddEnable(false);
}

void TitleSpark::DebugDraw()
{
	ImGui::PushID(this);
	if (ImGui::CollapsingHeader("光の粒"))
	{
		SparkParam& p = m_Param;
		ImGui::SliderFloat("円のまわりの割合", &p.nearRate, 0.0f, 1.0f, "%.2f");
		ImGui::DragFloatRange2("円のまわりの範囲", &p.nearMin, &p.nearMax, 1.0f, 0.0f, 1000.0f);
		ImGui::DragFloatRange2("大きさ", &p.sizeMin, &p.sizeMax, 0.5f, 1.0f, 60.0f);
		ImGui::SliderFloat("漂う速さ", &p.drift, 0.0f, 100.0f, "%.1f");
		ImGui::DragFloatRange2("寿命", &p.lifeMin, &p.lifeMax, 0.1f, 0.5f, 20.0f);
		ImGui::SliderFloat("明るさ", &p.alpha, 0.0f, 1.0f, "%.2f");
		if (ImGui::Button("初期値に戻す"))
		{
			p = SparkParam();
		}
	}
	ImGui::PopID();
}