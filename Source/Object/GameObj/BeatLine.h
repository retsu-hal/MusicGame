#pragma once
#include "main.h"
#include "GameObject.h"

struct ShaderSet;

// 拍の線。1拍ごとに細い線、4拍(1小節)ごとに太い線を床に流す
// 線の位置は毎フレーム「今の曲の時刻」から計算するので、Update はいらない
class BeatLine : public GameObject
{
private:
	ID3D11ShaderResourceView* m_WhiteTex = nullptr;
	const ShaderSet* m_Shader = nullptr;

public:
	void Init() override;
	void Uninit() override;
	void Draw() override;
};
