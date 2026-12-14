#pragma once
#include <string>
#include <vector>
#include "Easing.h"

// 名前つきの区間1個ぶん
struct TimelineClip
{
	std::string name;		// 区間の名前
	float startTime;		// 始まる時刻(秒)
	float duration;			// 長さ(秒)
	Ease  ease;				// 進み方
};

class Timeline
{
private:
	std::vector<TimelineClip> m_Clips;
	float m_Time = 0.0f;	// 時計(全区間で共通の1本)

	const TimelineClip* Find(const std::string& name) const;	// 名前で探す。無ければ nullptr

public:
	void Add(const std::string& name, float startTime, float duration, Ease ease = Ease::Linear);
	void Clear();								// 区間を全部消して時計も0に
	void Update(float dt) { m_Time += dt; }
	void Reset() { m_Time = 0.0f; }				// 時計だけ0に戻す(もう一回再生)

	float GetRate(const std::string& name) const;	// 0〜1(イージング済み)
	bool  IsFinished() const;					// 全区間が終わったか
	float GetTime() const { return m_Time; }
};