#pragma once
#include <cmath>
#include <DirectXMath.h>

// イージングの種類
enum class Ease
{
	Linear,			// まっすぐ
	In,					// 最初ゆっくり
	Out,					// 最初に一気に
	InOut,				// S字
	OutCubic,		// スッと止まる
	OutBack,			// 少し行き過ぎて戻る
};

// t(0〜1) → 進んだ割合(0〜1)
namespace Easing
{
	inline float Linear(float t) { return t; }
	inline float In(float t) { return 1.0f - std::cos(t * DirectX::XM_PIDIV2); }
	inline float Out(float t) { return std::sin(t * DirectX::XM_PIDIV2); }
	inline float InOut(float t) { return 0.5f - 0.5f * std::cos(t * DirectX::XM_PI); }
	inline float OutCubic(float t)
	{
		float u = 1.0f - t;
		return 1.0f - std::pow(u, 3.0f);
	}

	inline float OutBack(float t)
	{
		const float c1 = 1.70158f;
		const float c3 = c1 + 1.0f;
		return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
	}

	// 種類を選んで呼ぶ
	inline float Apply(float t, Ease ease)
	{
		switch (ease)
		{
			case Ease::In:    return In(t);
			case Ease::Out:   return Out(t);
			case Ease::InOut: return InOut(t);
			case Ease::OutCubic: return OutCubic(t);
			case Ease::OutBack:  return OutBack(t);
			default:          return Linear(t);
		}
	}
}