#pragma once
#include "Scene.h"
#include <thread>
#include <atomic>
#include <vector>
#include <string>

class LoadScene : public Scene
{
private:
	std::thread m_Thread;						// 読み込み用のスレッド(ワーカー)
	std::atomic<int>  m_Done{ 0 };				// 読み終わった数(ワーカーが増やして、メインが読む)
	std::atomic<bool> m_Finished{ false };		// true: ワーカーが全部読み終わった
	int m_Total = 0;							// 読むものの数(Init で決めて、あとは変えない)
	std::vector<std::wstring> m_TexturePaths;	// 先読みする画像のパス(Init で作って、あとは変えない)

	float m_Time = 0.0f;						// シーンが始まってからの時間
	bool  m_IsLeaving = false;					// true: ゲームへ出ていく途中

	class Polygon2D* m_Fade = nullptr;			// フェード用の黒い板
	float m_FadeTime = 0.0f;
	class Polygon2D* m_Ring = nullptr;			
	static const int NUM_MAX = 4;			// "100%" で4文字
	class Polygon2D* m_PctChar[NUM_MAX] = {};	// % の数字

	void Worker();								// ワーカースレッドで動く関数

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
};