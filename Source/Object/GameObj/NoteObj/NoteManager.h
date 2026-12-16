#pragma once
#include "GameObject.h"
#include "Chart.h"
#include "Judge.h"

#include "GameSession.h"
#include <vector>
#include <string>
#include <deque>

class Audio;
class Score;
class Combo;
class NoteBase;
class Effect;

// マウスの移動の記録1個(左右フリック用)
struct MouseSample
{
	double time;  // 曲の時刻(秒)
	float move;	  // そのフレームで動いた量(レーン単位。端で止める前)
	float startX; // 動く前のカーソルの位置
};

// ノーツの管理:譜面を読んで各ノーツに配る・段の状態・判定結果を配る・リザルト用の集計
// 描画はしない(ノーツは各ノーツが自分で描く)
class NoteManager : public GameObject
{
private:
	Chart m_Chart;
	Audio *m_Music = nullptr;		 // ステップ5で GameScene に引っ越す
	std::vector<NoteBase *> m_Notes; // ノーツの種類(TapNote など)。中身は Manager が持っている

	Score *m_Score = nullptr;
	Combo *m_Combo = nullptr;
	Effect *m_Effect = nullptr;

	// カーソル
	float m_CursorX = 0.0f;
	std::deque<MouseSample> m_MouseLog;

	// 集計(リザルト用)
	int m_Count[(int)Judge::Max] = {}; // 判定ごとの回数
	int m_TotalJudges = 0;			   // 判定の回数の合計(達成率の分母)
	int    m_Fast = 0;			// 早かった回数(PERFECT は数えない)
	int    m_Slow = 0;			// 遅かった回数(PERFECT は数えない)
	double m_OffsetSumMs = 0.0;	// ずれの合計(ms)。平均を出すのに使う
	int    m_OffsetCount = 0;	// ずれを足した回数
	int    m_Timing[PlayResult::TIMING_BINS] = {};	// ずれのグラフ。箱ごとの回数

	// 曲の終わり
	double m_EndTime = 0.0;
	bool m_Finished = false;

	void Finish();

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void DebugDraw() override; // F1 のデバッグ画面の「楽曲」欄

	bool LoadChart(const std::string &path);
	void Play();
	void SeekTo(double sec);   // デバッグ用：曲の好きな位置へ飛ぶ
	double GetLength() const;  // 曲の長さ（秒）
	void OnJudge(Judge judge, int lane, double diff, int width = 1); // ノーツが判定したら呼ぶ

	const Chart &GetChart() const { return m_Chart; }
	bool IsFinished() const { return m_Finished; }
	float GetCursorX() const { return m_CursorX; }
	float GetFlickMove() const;
	float GetFlickStartX() const;
	void ClearFlick() { m_MouseLog.clear(); }
};