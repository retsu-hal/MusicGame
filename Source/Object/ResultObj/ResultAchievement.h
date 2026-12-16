#pragma once
#include "GameObject.h"
#include <vector>

class ResultAchievement : public GameObject
{
private:
	static const int NUM_MAX = 7;				// 達成率の最大の文字数("101.00%")
	class Polygon2D* m_AchieveChar[NUM_MAX] = {};	// 達成率の数字(1文字ずつ。中身は Update で入れる)
	int   m_AchieveTarget = 0;							// 最後に見せる達成率(0.01% 単位。10088 = 100.88%)

	class Polygon2D* m_Rank = nullptr;					// ランクの画像
	float m_RankWidth = 0.0f;							// ランクの元の大きさ(RANK_SCALE を掛けたあと)
	float m_RankHeight = 0.0f;
	bool  m_RankShown = false;							// ランクを出したか(音を1回だけ鳴らすため)

	std::vector<class Polygon2D*> m_Badge;				// バッジの板と文字(取れてないときは空)

	float m_Time = 0.0f;								// 出てからの時間
	class Audio* m_RankSE = nullptr;					// ランクが出たときの音

public:
	void Init() override;
	void Update() override;
};