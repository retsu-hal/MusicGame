#pragma once
#include "GameObject.h"

class Polygon2D;
class Audio;

struct WaveParam
{
	float cx = 1582.0f;			// 波の真ん中(今の音量が入る所)
	float cy = 556.0f;
	float left = 960.0f;			// 左の端
	float right = 1920.0f;		// 右の端
	float spacing = 6.0f;		// 棒の間隔(px)
	float width = 2.0f;			// 棒の太さ(px)
	float maxLen = 70.0f;		// 一番伸びたときの片側の長さ(px)
	float fade = 450.0f;			// 真ん中から離れると小さくなる距離(px)
	float alpha = 0.8f;			// 明るさ
	float speed = 3.0f;			// 波が外へ流れる速さ
	float waveLen = 40.0f;		// 波の山と山の間(px)
	float buzzRate = 30.0f;	// 1秒に何回ガタガタが切り替わるか
	float buzz = 0.7f;				// ガタガタの強さ(0 でなめらか、1 で全部ランダム)
	float spike = 0.06f;			// トゲが出る確率(1本ごと)
};

class TitleMusicWave : public GameObject
{
private:
	static const int HISTORY = 128;		// 履歴の数(真ん中から端までの本数より多ければOK)

	Polygon2D* m_Bar = nullptr;			// 棒の板(1枚を使い回して何本も描く)
	float m_Fade = 0.0f;						// 出てくる演出の濃さ
	float m_Time = 0.0f;						
	WaveParam m_Param;

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
	void DebugDraw() override;

	void SetFade(float fade) { m_Fade = fade; }
};