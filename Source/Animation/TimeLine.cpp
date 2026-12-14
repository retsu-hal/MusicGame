#include "Timeline.h"
#include <algorithm>

void Timeline::Add(const std::string& name, float startTime, float duration, Ease ease)
{
	m_Clips.push_back({ name, startTime, duration, ease });
}

void Timeline::Clear()
{
	m_Clips.clear();
	m_Time = 0.0f;
}

const TimelineClip* Timeline::Find(const std::string& name) const
{
	for (const auto& c : m_Clips)
	{
		if (c.name == name) return &c;
	}
	return nullptr;
}

float Timeline::GetRate(const std::string& name) const
{
	const TimelineClip* c = Find(name);
	if (c == nullptr) return 0.0f;		// 名前が無い

	// 長さ0の区間は「始まったら即1」
	if (c->duration <= 0.0f)
	{
		if (m_Time >= c->startTime)
		{
			return 1.0f;
		}
		return 0.0f;
	}

	float t = (m_Time - c->startTime) / c->duration;	// 始まる前はマイナス、終わったら1超え
	t = std::clamp(t, 0.0f, 1.0f);						// 0〜1に収める
	return Easing::Apply(t, c->ease);					// 進み方を曲げる
}

bool Timeline::IsFinished() const
{
	for (const auto& c : m_Clips)
	{
		if (m_Time < c.startTime + c.duration) return false;	// まだ終わってない区間がある
	}
	return true;
}