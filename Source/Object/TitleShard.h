#pragma once
#include "GameObject.h"

class Polygon2D;

struct ShardParam
{
	float cx = 1582.0f;			// 円の中心
	float cy = 556.0f;
	float spawnR = 230.0f;		// 生まれる半径(内側)
	float spawnW = 90.0f;		// 生まれる帯の幅(spawnR 〜 spawnR + spawnW)
	float rate = 12.0f;			// 1秒に何個生まれるか
	float speedMin = 20.0f;		// 外へ飛ぶ速さ(px/秒)
	float speedMax = 90.0f;
	float sizeMin = 10.0f;		// 大きさ(px)
	float sizeMax = 45.0f;
	float lifeMin = 3.0f;		// 消えるまでの時間(秒)
	float lifeMax = 6.0f;
	float alpha = 0.7f;
};

// 円のまわりから飛び散る三角の破片
class TitleShard : public GameObject
{
private:
	struct Shard
	{
		bool  active = false;
		float x, y;				// 位置
		float vx, vy;			// 速度
		float angle, spin;		// 角度と回る速さ
		float size;
		float time, life;		// 生まれてからの時間 / 寿命
	};
	static const int MAX = 128;	// 同時に出せる最大数

	Shard m_Shard[MAX];
	Polygon2D* m_Plate = nullptr;	// 破片の板(使い回す)
	float m_SpawnTimer = 0.0f;
	float m_Fade = 0.0f;
	ShardParam m_Param;

	void Spawn();					// 空いてる所に1個生む

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
	void DebugDraw() override;

	void SetFade(float fade) { m_Fade = fade; }
};