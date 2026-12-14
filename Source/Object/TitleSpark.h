#pragma once
#include "GameObject.h"

class Polygon2D;

struct SparkParam
{
	float cx = 1582.0f;			// 円の中心(粒が集まる所)
	float cy = 556.0f;
	float nearRate = 0.7f;		// 円のまわりに出る割合(残りは画面のどこか)
	float nearMin = 120.0f;		// 円のまわりの範囲(半径)
	float nearMax = 480.0f;
	float sizeMin = 4.0f;		// 大きさ(px)
	float sizeMax = 14.0f;
	float drift = 12.0f;		// 漂う速さ(px/秒)
	float lifeMin = 4.0f;		// 寿命(秒)
	float lifeMax = 9.0f;
	float alpha = 0.8f;
};

// ゆっくり漂って瞬く光の粒
class TitleSpark : public GameObject
{
private:
	struct Spark
	{
		float x, y;				// 位置
		float vx, vy;			// 漂う速度
		float size;
		float time, life;		// 生まれてからの時間 / 寿命
		float blink, phase;		// 瞬く速さ / ずらし
	};
	static const int COUNT = 120;	// 粒の数(ずっとこの数)

	Spark m_Spark[COUNT];
	Polygon2D* m_Plate = nullptr;
	float m_Fade = 0.0f;
	SparkParam m_Param;

	void Reset(Spark& s);			// 1粒を新しい場所で生まれ直させる

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
	void DebugDraw() override;

	void SetFade(float fade) { m_Fade = fade; }
};