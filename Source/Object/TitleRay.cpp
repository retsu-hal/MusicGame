#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "Polygon2D.h"
#include "TitleRay.h"
#include <cmath>
#include <cstdlib>

static float RandRange(float min, float max)
{
	return min + (max - min) * ((float)rand() / RAND_MAX);
}

void TitleRay::Init()
{
	m_Plate = new Polygon2D();
	m_Plate->Init(0.0f, 0.0f, 1.0f, 1.0f, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Plate->SetColor(XMFLOAT4(0.5f, 0.45f, 1.0f, 1.0f));	// 青紫
	m_Plate->SetGradientAlpha(1.0f, 0.0f);					// 根元は明るく、先は透明(1回だけ設定)

	for (int i = 0; i < COUNT; i++)
	{
		Reset(m_Ray[i]);
		m_Ray[i].time = RandRange(0.0f, m_Ray[i].life);
	}
}

void TitleRay::Uninit()
{
	m_Plate->Uninit();
	delete m_Plate;
	m_Plate = nullptr;
}

void TitleRay::Reset(Ray& r)
{
	const RayParam& p = m_Param;
	r.angle = RandRange(0.0f, XM_2PI);
	r.start = RandRange(p.startMin, p.startMax);
	r.len = RandRange(p.lenMin, p.lenMax);
	r.time = 0.0f;
	r.life = RandRange(p.lifeMin, p.lifeMax);
	r.bright = RandRange(0.3f, 1.0f);
}

void TitleRay::Update()
{
	float dt = Manager::GetDeltaTime();
	for (int i = 0; i < COUNT; i++)
	{
		m_Ray[i].time += dt;
		if (m_Ray[i].time >= m_Ray[i].life)
		{
			Reset(m_Ray[i]);		// 寿命が来たら別の向きで生まれ直す
		}
	}
}

void TitleRay::Draw()
{
	const RayParam& p = m_Param;
	if (m_Fade <= 0.0f) { return; }

	Renderer::SetAddEnable(true);
	for (int i = 0; i < COUNT; i++)
	{
		const Ray& r = m_Ray[i];
		float life = sinf(r.time / r.life * XM_PI);		// ふわっと出て、ふわっと消える

		//原点から右(+x)に向かって伸びる板を作る → 回して向きを変える → 円の中心へ
		m_Plate->SetRect(r.start, -p.width * 0.5f, r.len, p.width);
		m_Plate->SetRotation(Vector3(0.0f, 0.0f, r.angle));
		m_Plate->SetPosition(Vector3(p.cx, p.cy, 0.0f));
		m_Plate->SetAlpha(p.alpha * r.bright * life * m_Fade);
		m_Plate->Draw();
	}
	Renderer::SetAddEnable(false);
}

void TitleRay::DebugDraw()
{
	ImGui::PushID(this);
	if (ImGui::CollapsingHeader("放射状の線"))
	{
		RayParam& p = m_Param;
		ImGui::DragFloatRange2("始まる半径", &p.startMin, &p.startMax, 1.0f, 0.0f, 1000.0f);
		ImGui::DragFloatRange2("長さ", &p.lenMin, &p.lenMax, 1.0f, 10.0f, 2000.0f);
		ImGui::SliderFloat("太さ", &p.width, 0.5f, 6.0f, "%.1f");
		ImGui::DragFloatRange2("寿命", &p.lifeMin, &p.lifeMax, 0.1f, 0.5f, 20.0f);
		ImGui::SliderFloat("明るさ", &p.alpha, 0.0f, 1.0f, "%.2f");
		if (ImGui::Button("初期値に戻す"))
		{
			p = RayParam();
		}
	}
	ImGui::PopID();
}