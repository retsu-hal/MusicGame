//==============================================================================
//インクルード
//==============================================================================
#include "main.h"
#include "Manager.h"
#include "Polygon2D.h"
#include "NumberAtlas.h"	// AtlasCell(数字アトラスのマスの番号)
#include "LoadScene.h"
#include "GameScene.h"
#include "GameSession.h"
#include "TextureManager.h"
#include "Audio.h"
#include "Chart.h"
#include <filesystem>
#include <algorithm>
#include <cstring>

//==============================================================================
//マクロ宣言
//==============================================================================
#define FADE_TIME      (0.5f)		// フェードにかける時間(秒)
#define MIN_SHOW_TIME  (0.8f)		// 一瞬で読み終わっても、これだけは見せる(チカッとしないように)
#define PCT_DIGIT      (96.0f)		// % の数字1マスの大きさ
#define PCT_CY         (530.0f)		// % の数字の中心の y(リングの真ん中に)
#define DIGIT_STEP_RATE (0.525f)	// 数字1文字の送り幅(マスに対する割合)
#define RING_HALF      (450.0f)		// リングの板の半分の大きさ(シェーダーの「端 = 1.0」がここ)

//==============================================================================
//グローバル変数
//==============================================================================
static const XMFLOAT4 COLOR_SELECTED = { 0.949f, 0.941f, 0.980f, 1.0f };	// #F2F0FA
static const XMFLOAT4 COLOR_ACCENT = { 0.435f, 0.890f, 1.0f,   1.0f };	// #6FE3FF

//==============================================================================
//初期化処理
//==============================================================================
void LoadScene::Init()
{
	const WCHAR* WHITE = L"asset\\texture\\00_Common\\icon\\white_square.png";

	//---------- 自分の画面(ここで使う画像は、スレッドを始める前に読んでおく) ----------
	Manager::AddGameObject<Polygon2D>()->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, L"asset\\texture\\03_Result\\ResultBG.png");

	m_Ring = Manager::AddGameObject<Polygon2D>();
	m_Ring->Init(SCREEN_WIDTH * 0.5f - RING_HALF, SCREEN_HEIGHT * 0.5f - RING_HALF, RING_HALF * 2.0f, RING_HALF * 2.0f, WHITE);
	m_Ring->SetPixelShader("shader\\LoadRingPS.cso");
	m_Ring->SetColor(XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));

	for (int i = 0; i < NUM_MAX; i++)
	{
		m_PctChar[i] = Manager::AddGameObject<Polygon2D>();
		m_PctChar[i]->Init(0.0f, 0.0f, PCT_DIGIT, PCT_DIGIT, L"asset\\texture\\00_Common\\number_atlas_512.png");
		m_PctChar[i]->SetColor(COLOR_SELECTED);
		m_PctChar[i]->SetAlpha(0.0f);
	}

	m_Fade = Manager::AddGameObject<Polygon2D>();
	m_Fade->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, WHITE);
	m_Fade->SetColor(XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f));

	//---------- 先読みする画像のリストを作る(02_Play の中の png / jpg を全部) ----------
	m_TexturePaths.clear();
	for (const auto& entry : std::filesystem::recursive_directory_iterator(L"asset\\texture\\02_Play"))
	{
		if (!entry.is_regular_file())
		{
			continue;
		}
		std::wstring ext = entry.path().extension().wstring();
		if (ext == L".png" || ext == L".jpg")
		{
			m_TexturePaths.push_back(entry.path().wstring());
		}
	}

	//読むものの数 = 譜面 1 + 曲 1 + 画像の数
	m_Total = 2 + (int)m_TexturePaths.size();
	m_Done = 0;
	m_Finished = false;
	m_Time = 0.0f;
	m_FadeTime = 0.0f;
	m_IsLeaving = false;

	//---------- ワーカースレッドを始める(ここから Worker() が裏で動き出す) ----------
	m_Thread = std::thread(&LoadScene::Worker, this);
}

//==============================================================================
//ワーカースレッド(ここではファイルを読むだけ。AddGameObject や描画はしない)
//==============================================================================
void LoadScene::Worker()
{
	//WIC(画像の読み込み)を使うスレッドは、それぞれ COM の初期化が要る
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);

	//1. 譜面(曲のファイル名を知るため)
	Chart chart;
	bool chartOk = chart.Load(GameSession::chartPath);
	m_Done++;

	//2. 曲の WAV を先読み(GameScene の Audio::Load がキャッシュから受け取る)
	if (chartOk)
	{
		Audio::Preload(chart.audioPath.c_str());
	}
	m_Done++;

	//3. 画像を先読み(TextureManager の m_Pool に入る。GameScene ではそれが使われる)
	for (const std::wstring& path : m_TexturePaths)
	{
		TextureManager::Load(path.c_str());
		Sleep(45);
		m_Done++;
	}

	CoUninitialize();
	m_Finished = true;		// 最後に「終わった」印を立てる
}

//==============================================================================
//終了処理
//==============================================================================
void LoadScene::Uninit()
{
	//スレッドが動いたままシーンを消すと落ちるので、終わるまで待つ
	if (m_Thread.joinable())
	{
		m_Thread.join();
	}
}

//==============================================================================
//更新処理
//==============================================================================
void LoadScene::Update()
{
	m_Time += Manager::GetDeltaTime();

	//フェード
	m_FadeTime += Manager::GetDeltaTime();
	float t = std::min(m_FadeTime / FADE_TIME, 1.0f);
	if (m_IsLeaving)
	{
		m_Fade->SetAlpha(t);
	}
	else
	{
		m_Fade->SetAlpha(1.0f - t);
	}

	//進み具合(0.0 〜 1.0)
	float rate = 0.0f;
	if (m_Total > 0)
	{
		rate = (float)m_Done / m_Total;
	}

	//リングの更新
	m_Ring->SetParam(XMFLOAT4(m_Time, rate, 0.0f, 0.0f));

	//% の数字(真ん中そろえ)
	char text[8];
	sprintf_s(text, "%d%%", (int)(rate * 100.0f));
	int   length = (int)strlen(text);
	float step = PCT_DIGIT * DIGIT_STEP_RATE;
	float x = SCREEN_WIDTH * 0.5f - step * length * 0.5f;
	for (int i = 0; i < NUM_MAX; i++)
	{
		if (i >= length)
		{
			m_PctChar[i]->SetAlpha(0.0f);
			continue;
		}
		int   cell = AtlasCell(text[i]);
		float centerX = x + step * i + step * 0.5f;
		m_PctChar[i]->SetRect(centerX - PCT_DIGIT * 0.5f, PCT_CY - PCT_DIGIT * 0.5f, PCT_DIGIT, PCT_DIGIT);
		m_PctChar[i]->SetUV((cell % 4) * 0.25f, (cell / 4) * 0.25f, 0.25f, 0.25f);
		m_PctChar[i]->SetAlpha(1.0f);
	}

	//読み終わって、最低表示時間もたったらゲームへ
	if (!m_IsLeaving && m_Finished && m_Time >= MIN_SHOW_TIME)
	{
		Manager::ChangeScene<GameScene>(FADE_TIME);
		m_IsLeaving = true;
		m_FadeTime = 0.0f;
	}
}

//==============================================================================
//描画処理
//==============================================================================
void LoadScene::Draw()
{}