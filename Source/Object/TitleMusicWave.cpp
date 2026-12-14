/*==============================================================================

[TitleMusicWave.cpp]
														Author :Watanabe Retsu
														Date   :2026/12/06
--------------------------------------------------------------------------------
・音に合わせた波の波形
==============================================================================*/

//==============================================================================
//インクルード
//==============================================================================
#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "Polygon2D.h"
#include "TitleMusicWave.h"
#include <cmath>
//==============================================================================
//マクロ宣言
//==============================================================================

//==============================================================================
//プロトタイプ宣言
//==============================================================================

//==============================================================================
//グローバル変数
//==============================================================================

//==============================================================================
//初期化処理
//==============================================================================
void TitleMusicWave::Init()
{
	//棒の板を1枚だけ作る(Manager には登録しない。描くのは自分の Draw)
	m_Bar = new Polygon2D();
	m_Bar->Init(0.0f, 0.0f, 1.0f, 1.0f, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Bar->SetColor(XMFLOAT4(0.6f, 0.5f, 1.0f, 1.0f));	// 青紫
}
//==============================================================================
//終了処理
//==============================================================================
void TitleMusicWave::Uninit()
{
	//自分で new したので、自分で片付ける
	m_Bar->Uninit();
	delete m_Bar;
	m_Bar = nullptr;
}

//==============================================================================
//更新処理
//==============================================================================
void TitleMusicWave::Update()
{
	m_Time += Manager::GetDeltaTime();
}

//==============================================================================
//描画処理
//==============================================================================
void TitleMusicWave::Draw()
{
	if (m_Fade <= 0.0f) { return; }		// まだ出てない

	Renderer::SetAddEnable(true);		// 光の線なので加算

	//左の端から右の端まで、spacing ごとに棒を立てる
	int count = (int)((m_Param.right - m_Param.left) / m_Param.spacing);
	for (int i = 0; i <= count; i++)
	{
		float x = m_Param.left + i * m_Param.spacing;

		//真ん中から何本ぶん離れているか
		float dist = fabsf(x - m_Param.cx);
		int h = (int)(dist / m_Param.spacing);
		if (h >= HISTORY) { continue; }

		//真ん中から離れるほど小さく(ガウス)  ← これが env。残す
		float env = expf(-(dist / m_Param.fade) * (dist / m_Param.fade));

		//ビリビリ:buzzRate 回/秒 で切り替わるランダム。棒ごと・時間ごとに違う値
		int tick = (int)(m_Time * m_Param.buzzRate);

		float s1 = sinf(i * 12.9898f + tick * 78.233f) * 43758.5453f;
		float n = s1 - floorf(s1);				// 小数部分だけ取る(0〜1)
		float jag = 1.0f - m_Param.buzz + m_Param.buzz * n;

		//たまにトゲ(別のランダムが spike より小さい棒だけ長く)
		float s2 = sinf(i * 39.346f + tick * 11.135f) * 43758.5453f;
		float n2 = s2 - floorf(s2);
		if (n2 < m_Param.spike)
		{
			jag = 1.8f;
		}

		//真ん中からの距離と時間で決まる波
		float phase = dist / m_Param.waveLen - m_Time * m_Param.speed;
		float v = 0.5f + 0.3f * sinf(phase) + 0.2f * sinf(phase * 2.7f + 1.3f);

		float len = 2.0f + v * m_Param.maxLen * env * jag;

		//中心線から上下に同じ長さ
		m_Bar->SetRect(x - m_Param.width * 0.5f, m_Param.cy - len, m_Param.width, len * 2.0f);
		m_Bar->SetAlpha(m_Param.alpha * m_Fade * (0.3f + 0.7f * env) * (0.6f + 0.4f * n));
		m_Bar->Draw();
	}

	Renderer::SetAddEnable(false);
}


//==============================================================================
//ImGui描画処理
//==============================================================================
void TitleMusicWave::DebugDraw()
{
	ImGui::PushID(this);
	if (ImGui::CollapsingHeader("横の波形"))
	{
		ImGui::DragFloat("真ん中X", &m_Param.cx, 1.0f);
		ImGui::DragFloat("真ん中Y", &m_Param.cy, 1.0f);
		ImGui::DragFloat("左の端", &m_Param.left, 1.0f);
		ImGui::DragFloat("右の端", &m_Param.right, 1.0f);
		ImGui::SliderFloat("間隔(px)", &m_Param.spacing, 2.0f, 20.0f, "%.1f");
		ImGui::SliderFloat("太さ(px)", &m_Param.width, 1.0f, 10.0f, "%.1f");
		ImGui::SliderFloat("最大の長さ", &m_Param.maxLen, 10.0f, 300.0f, "%.0f");
		ImGui::SliderFloat("消えていく距離", &m_Param.fade, 100.0f, 1000.0f, "%.0f");
		ImGui::SliderFloat("明るさ", &m_Param.alpha, 0.0f, 1.0f, "%.2f");
		ImGui::SliderFloat("流れる速さ", &m_Param.speed, -10.0f, 10.0f, "%.1f");
		ImGui::SliderFloat("波の間隔(px)", &m_Param.waveLen, 5.0f, 200.0f, "%.0f");
		ImGui::SliderFloat("ビリビリの速さ", &m_Param.buzzRate, 0.0f, 60.0f, "%.0f");
		ImGui::SliderFloat("ビリビリの強さ", &m_Param.buzz, 0.0f, 1.0f, "%.2f");
		ImGui::SliderFloat("トゲの確率", &m_Param.spike, 0.0f, 0.3f, "%.2f");
		if (ImGui::Button("初期値に戻す"))
		{
			m_Param = WaveParam();
		}
	}
	ImGui::PopID();
}