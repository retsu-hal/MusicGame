#pragma once
#include <cmath>
#include <DirectXMath.h>

// イージングの種類
enum class Ease
{
	Linear,		// まっすぐ
	In,			// 最初ゆっくり
	Out,		// 最初に一気に
	InOut,		// S字
};

// t(0〜1) → 進んだ割合(0〜1)
namespace Easing
{
	inline float Linear(float t) { return t; }
	inline float In(float t) { return 1.0f - std::cos(t * DirectX::XM_PIDIV2); }
	inline float Out(float t) { return std::sin(t * DirectX::XM_PIDIV2); }
	inline float InOut(float t) { return 0.5f - 0.5f * std::cos(t * DirectX::XM_PI); }

	// 種類を選んで呼ぶ
	inline float Apply(float t, Ease ease)
	{
		switch (ease)
		{
			case Ease::In:    return In(t);
			case Ease::Out:   return Out(t);
			case Ease::InOut: return InOut(t);
			default:          return Linear(t);
		}
	}
}