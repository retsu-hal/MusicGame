#pragma once
#include "GameObject.h"

class Polygon2D;

struct RayParam
{
	float cx = 1582.0f;			// 円の中心
	float cy = 556.0f;
	float startMin = 280.0f;	// 線が始まる半径
	float startMax = 360.0f;
	float lenMin = 300.0f;		// 線の長さ(px)
	float lenMax = 1000.0f;
	float width = 1.5f;			// 太さ(px)
	float lifeMin = 3.0f;			// 寿命(秒)
	float lifeMax = 7.0f;
	float alpha = 0.35f;
};

// 円の外から伸びる、放射状の細い光の線
class TitleRay : public GameObject
{
private:
	struct Ray
	{
		float angle;			// 向き(ラジアン)
		float start, len;		// 始まる半径 / 長さ
		float time, life;
		float bright;			// 線ごとの明るさの差
	};
	static const int COUNT = 28;

	Ray m_Ray[COUNT];
	Polygon2D* m_Plate = nullptr;
	float m_Fade = 0.0f;
	RayParam m_Param;

	void Reset(Ray& r);

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
	void DebugDraw() override;

	void SetFade(float fade) { m_Fade = fade; }
};