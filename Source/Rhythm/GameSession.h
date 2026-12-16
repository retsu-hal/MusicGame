#pragma once
#include <string>

// 1回のプレイの結果
struct PlayResult
{
	std::string title;
	double achievement = 0.0;
	int score      = 0;
	int perfect    = 0;
	int great      = 0;
	int good       = 0;
	int bad = 0;
	int miss       = 0;
	int maxCombo   = 0;
	int totalNotes = 0;

	// 詳細ページ用(MISS は入らない)
	static constexpr int    TIMING_BINS    = 27;		// ずれのグラフの箱の数(10ms ずつ、-135〜+135ms)
	static constexpr double TIMING_BIN_MS  = 10.0;		// 箱1つの幅(ms)
	static constexpr double TIMING_LEFT_MS = -135.0;	// 一番左の箱の左端(ms)
	int    fast = 0;						// 早かった回数(PERFECT は数えない)
	int    slow = 0;						// 遅かった回数(PERFECT は数えない)
	double avgOffsetMs = 0.0;				// ずれの平均(ms)。マイナスなら早め
	int    timing[TIMING_BINS] = {};		// ずれのグラフ。箱ごとの回数
};

// シーンをまたいで受け渡す情報（選曲 → ゲーム → リザルト）
//   static inline（C++17）なので cpp に実体を書かなくてよい
class GameSession
{
public:
	static inline std::string chartPath = "asset\\chart\\01_tutorial.json";   // 遊ぶ譜面
	static inline PlayResult  result;                                   // 直前のプレイ結果

	static inline int songIndex = 0;	// 選曲画面で選んでいた曲(SongList::songs の番号)
	static inline int difficulty = 0;	// 選んでいた難易度(DIFFICULTY の値)

	static inline bool settingsFromSelect = false;	// true なら設定画面を選曲画面から開いた(戻り先が選曲画面)

	static inline bool tutorial = false;	// true なら今の曲はチュートリアル(最初にヘルプを出す)
};
