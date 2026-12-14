#pragma once
#include "Polygon2D.h"

struct  RingParam
{
	float cx = 1582.0f;			// 中心(背景の丸に合わせる)
	float cy = 556.0f;
	float radius = 250.0f;		// 半径
	float speed = 0.8f;			// 回る速さ(ラジアン/秒。6.28 で 1 秒 1 周)
	float base = 0.25f;			// 光の頭から遠い所の明るさ
	float alpha = 0.9f;			// 全体の明るさ
	float thickness = 2.0f;		// 芯の太さ
	float glow = 12.0f;			// にじみの幅
	float tail = 6.0f;				// 尾の短さ
};

class TitleRing :public Polygon2D
{
private:
	RingParam m_Param;	// リングのパラメータ
	float m_Angle=0.0f;		// リングの角度
	float m_Fade = 0.0f;	// フェードイン・アウトの値(0.0～1.0)
public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

	void DebugDraw()override;	// デバッグ描画
	void SetFade(float fade){ m_Fade = fade;}
	void SetRingParam(const RingParam& param) { m_Param = param; }
};

