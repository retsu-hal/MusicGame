#pragma once
#include "NoteBase.h"
#include "Judge.h"
#include "Lane.h"
#include <vector>

struct ShaderSet;

// タップノーツ1個ぶんのデータ
struct TapData
{
	double time = 0.0; // 叩く時刻(秒)
	int lane = 0;
	int layer = 0;			   // 0:下段 1:上段
	Judge judge = Judge::None; // 判定の結果(None = まだ)
};

// タップノーツ全部。レイヤー2(床と判定ラインの間)
class TapNote : public NoteBase
{
private:
	Layout m_Layout;
	std::vector<TapData> m_Notes; // 時刻の順に並んでいる
	const ShaderSet *m_Shader = nullptr;

	// TapNote.h
	ID3D11ShaderResourceView* m_TapTexture[2] = {}; 
	void JudgeLane(int lane, int layer, double hitTime); // キーが押されたレーンを判定
	void SetJudge(TapData &note, Judge judge, double diff);

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

	void Load(const Chart &chart) override;
	void Reset(double startSec) override;
	int GetJudgeCount() const override { return (int)m_Notes.size(); }
	double GetLastTime() const override
	{
		if (m_Notes.empty())
			return 0.0;
		return m_Notes.back().time;
	}
};