/*==============================================================================

[ResultAchievement.cpp]
														Author :Watanabe Retsu
														Date   :2026/12/16
--------------------------------------------------------------------------------

==============================================================================*/

//==============================================================================
//インクルード
//==============================================================================
#include "main.h"
#include "Manager.h"
#include "ResultAchievement.h"
#include "Polygon2D.h"
#include "GameSession.h"
#include "Input.h"
#include "Audio.h"
#include "Easing.h"
#include <algorithm>	// std::clamp
#include <cmath>
#include <cstring>

//==============================================================================
//マクロ宣言
//==============================================================================
// 達成率の輪(画面の右)
#define RING_CX             (1380.0f)	// 輪の中心
#define RING_CY             (515.0f)
#define RING_SIZE           (640.0f)	// 波形の輪を描く大きさ
#define RING_BASE_SIZE      (450.0f)	// 内側の暗い丸の直径
#define RANK_CY             (440.0f)	// ランク画像の中心の y
#define RANK_SCALE          (0.55f)		// ランク画像の倍率
#define ACHIEVE_LABEL_CY    (555.0f)	// 「ACHIEVEMENT」の中心の y
#define ACHIEVE_LABEL_SCALE (1.2f)
#define ACHIEVE_NUMBER_CY   (620.0f)	// 数字の中心の y
#define ACHIEVE_DIGIT       (84.0f)		// 数字1マスの大きさ
#define DIGIT_STEP_RATE     (0.525f)	// 数字1文字の送り幅(マスに対する割合)
#define NARROW_STEP_RATE    (0.25f)		// 「.」の送り幅

// FULL COMBO / ALL PERFECT のバッジ(輪の上)
#define BADGE_CY            (150.0f)
#define BADGE_SCALE         (0.9f)		// 板の倍率
#define BADGE_TEXT_SCALE    (0.72f)		// 文字の倍率

// 演出の時間(秒。出てからの時間 m_Time で見る)
#define COUNT_START      (0.3f)		// カウントアップを始める
#define COUNT_TIME       (1.2f)		// カウントアップにかける時間
#define RANK_START       (COUNT_START + COUNT_TIME + 0.1f)	// ランクが出始める
#define RANK_TIME        (0.25f)	// ランクが元の大きさになるまでの時間
#define RANK_POP_SCALE   (1.6f)		// ランクが出始めるときの倍率
#define BADGE_START      (RANK_START + RANK_TIME + 0.1f)	// バッジが出始める
#define BADGE_TIME       (0.3f)		// バッジが出きるまでの時間
#define INTRO_END        (BADGE_START + BADGE_TIME)		// 演出が全部終わる時間
#define SKIP_WAIT        (0.5f)		// これより前のクリックは飛ばしに使わない(ゲームの最後の打鍵対策)
//==============================================================================
//プロトタイプ宣言
//==============================================================================
//数字アトラスのマスの番号(左上から 0,1,2 … 右下が 15)
static int AtlasCell(char c)
{
	if (c >= '0' && c <= '9') return c - '0';	// '0'〜'9' → 0〜9
	if (c == '.') return 10;
	if (c == '%') return 11;
	if (c == '+') return 13;
	if (c == '-') return 14;
	return 15;									// ':'
}

//==============================================================================
//グローバル変数
//==============================================================================
static const XMFLOAT4 COLOR_SELECTED = { 0.949f, 0.941f, 0.980f, 1.0f };	// #F2F0FA
static const XMFLOAT4 COLOR_NORMAL = { 0.541f, 0.525f, 0.659f, 1.0f };	// #8A86A8
//==============================================================================
//初期化処理
//==============================================================================
void ResultAchievement::Init()
{
	m_Time = 0.0f;
	m_RankShown = false;

	//ランクが出たときの音(仮)
	GameObject* sound = Manager::AddGameObject<GameObject>();
	m_RankSE = sound->AddComponent< Audio >();
	m_RankSE->Load("asset\\audio\\se\\se_open.wav", Audio::TYPE_SE);

	const PlayResult& result = GameSession::result;

	//輪の内側の暗い丸(先に置いて、上に輪を重ねる)
	Polygon2D* ringBase = Manager::AddGameObject<Polygon2D>();
	ringBase->Init(RING_CX - RING_BASE_SIZE * 0.5f, RING_CY - RING_BASE_SIZE * 0.5f,
		RING_BASE_SIZE, RING_BASE_SIZE, L"asset\\texture\\03_Result\\icon\\circle.png");
	ringBase->SetColor(XMFLOAT4(0.059f, 0.051f, 0.125f, 0.8f));	// #0F0D20 を少し透かす

	//波形の輪
	Polygon2D* ring = Manager::AddGameObject<Polygon2D>();
	ring->Init(RING_CX - RING_SIZE * 0.5f, RING_CY - RING_SIZE * 0.5f,
		RING_SIZE, RING_SIZE, L"asset\\texture\\03_Result\\icon\\ring_wave.png");

	//ランク(配列は C → SSS+ の順。上の境目から見て、最初に届いたところで決まる)
	const WCHAR* rankFile[8] = {
		L"asset\\texture\\03_Result\\rank\\rank_c.png",
		L"asset\\texture\\03_Result\\rank\\rank_b.png",
		L"asset\\texture\\03_Result\\rank\\rank_a.png",
		L"asset\\texture\\03_Result\\rank\\rank_aa.png",
		L"asset\\texture\\03_Result\\rank\\rank_s.png",
		L"asset\\texture\\03_Result\\rank\\rank_ss.png",
		L"asset\\texture\\03_Result\\rank\\rank_sss.png",
		L"asset\\texture\\03_Result\\rank\\rank_sssp.png" };
	const float rankWidth[8] = { 159.0f, 161.0f, 158.0f, 222.0f, 158.0f, 221.0f, 285.0f, 326.0f };
	const float rankHeight[8] = { 231.0f, 233.0f, 231.0f, 233.0f, 231.0f, 231.0f, 233.0f, 231.0f };

	int rank = 0;										// C
	if (result.achievement >= 100.5)     rank = 7;		// SSS+
	else if (result.achievement >= 100.0) rank = 6;		// SSS
	else if (result.achievement >= 99.0)  rank = 5;		// SS
	else if (result.achievement >= 97.0)  rank = 4;		// S
	else if (result.achievement >= 94.0)  rank = 3;		// AA
	else if (result.achievement >= 90.0)  rank = 2;		// A
	else if (result.achievement >= 80.0)  rank = 1;		// B

	m_RankWidth = rankWidth[rank] * RANK_SCALE;
	m_RankHeight = rankHeight[rank] * RANK_SCALE;
	m_Rank = Manager::AddGameObject<Polygon2D>();
	m_Rank->Init(RING_CX - m_RankWidth * 0.5f, RANK_CY - m_RankHeight * 0.5f, m_RankWidth, m_RankHeight, rankFile[rank]);
	m_Rank->SetAlpha(0.0f);		// 最初は見せない(Update で出す)

	//「ACHIEVEMENT」
	float labelW = 174.0f * ACHIEVE_LABEL_SCALE;
	float labelH = 36.0f * ACHIEVE_LABEL_SCALE;
	Polygon2D* achieveLabel = Manager::AddGameObject<Polygon2D>();
	achieveLabel->Init(RING_CX - labelW * 0.5f, ACHIEVE_LABEL_CY - labelH * 0.5f, labelW, labelH,
		L"asset\\texture\\03_Result\\text\\achievement.png");
	achieveLabel->SetColor(COLOR_NORMAL);

	//達成率の数字(7文字ぶん作っておくだけ。並べるのは Update)
	m_AchieveTarget = (int)std::floor(result.achievement * 100.0 + 1e-6);	// 0.01% 単位
	for (int i = 0; i < NUM_MAX; i++)
	{
		m_AchieveChar[i] = Manager::AddGameObject<Polygon2D>();
		m_AchieveChar[i]->Init(RING_CX, ACHIEVE_NUMBER_CY, ACHIEVE_DIGIT, ACHIEVE_DIGIT, L"asset\\texture\\00_Common\\number_atlas_512.png");
		m_AchieveChar[i]->SetColor(COLOR_SELECTED);
		m_AchieveChar[i]->SetAlpha(0.0f);
	}

	//FULL COMBO / ALL PERFECT(取れたときだけ。両方なら ALL PERFECT)
	bool allPerfect = false;
	bool fullCombo = false;
	if (result.totalNotes > 0)
	{
		int judged = result.perfect 
				+ result.great 
				+ result.good 
				+ result.bad
				+ result.miss;	
		if (judged == result.totalNotes)	// 全部のノーツを判定し終わったときだけ
		{
			if (result.perfect == result.totalNotes)
			{
				allPerfect = true;
			}
			if (result.bad == 0 && result.miss == 0)
			{
				fullCombo = true;
			}
		}
	}

	m_Badge.clear();
	if (allPerfect || fullCombo)
	{
		float plateW = 384.0f * BADGE_SCALE;
		float plateH = 84.0f * BADGE_SCALE;
		Polygon2D* plate = Manager::AddGameObject<Polygon2D>();
		plate->Init(RING_CX - plateW * 0.5f, BADGE_CY - plateH * 0.5f, plateW, plateH,
			L"asset\\texture\\03_Result\\icon\\badge_plate.png");
		m_Badge.push_back(plate);

		const WCHAR* badgeFile = L"asset\\texture\\03_Result\\text\\full_combo.png";
		float badgeW = 210.0f * BADGE_TEXT_SCALE;
		if (allPerfect)
		{
			badgeFile = L"asset\\texture\\03_Result\\text\\all_perfect.png";
			badgeW = 219.0f * BADGE_TEXT_SCALE;
		}
		float badgeH = 47.0f * BADGE_TEXT_SCALE;

		Polygon2D* badge = Manager::AddGameObject<Polygon2D>();
		badge->Init(RING_CX - badgeW * 0.5f, BADGE_CY - badgeH * 0.5f, badgeW, badgeH, badgeFile);
		m_Badge.push_back(badge);

		for (Polygon2D* p : m_Badge)
		{
			p->SetAlpha(0.0f);		// 最初は見せない
		}
	}
}
//==============================================================================
//終了処理
//==============================================================================

//==============================================================================
//更新処理
//==============================================================================
void ResultAchievement::Update()
{
	m_Time += Manager::GetDeltaTime();

	//演出の途中で左クリックしたら、最後の状態まで飛ばす
	if (m_Time >= SKIP_WAIT && m_Time < INTRO_END)
	{
		if (Input::GetMouseTrigger(Input::MOUSE_LEFT))
		{
			m_Time = INTRO_END;
		}
	}

	//---------- 達成率のカウントアップ ----------
	float count = std::clamp((m_Time - COUNT_START) / COUNT_TIME, 0.0f, 1.0f);	// 0 → 1 に進む割合
	int value = (int)(m_AchieveTarget * Easing::OutCubic(count));			// 最後がゆっくりになるように曲げる

	char text[16];
	sprintf_s(text, "%d.%02d%%", value / 100, value % 100);	// 10088 → "100.88%"
	int   length = (int)strlen(text);
	float digitStep = ACHIEVE_DIGIT * DIGIT_STEP_RATE;
	float narrowStep = ACHIEVE_DIGIT * NARROW_STEP_RATE;

	//全体の幅を測って、真ん中そろえの左端を決める
	float total = 0.0f;
	for (int i = 0; i < length; i++)
	{
		if (text[i] == '.')
		{
			total += narrowStep;
		}
		else
		{
			total += digitStep;
		}
	}
	float x = RING_CX - total * 0.5f;

	//作っておいた7文字を並べ直す(使わない分は隠す)
	for (int i = 0; i < NUM_MAX; i++)
	{
		if (i >= length)
		{
			m_AchieveChar[i]->SetAlpha(0.0f);	// "0.00%" は5文字なので、6・7文字目は使わない
			continue;
		}

		float step = digitStep;
		if (text[i] == '.')
		{
			step = narrowStep;
		}
		int   cell = AtlasCell(text[i]);
		float centerX = x + step * 0.5f;

		m_AchieveChar[i]->SetRect(centerX - ACHIEVE_DIGIT * 0.5f, ACHIEVE_NUMBER_CY - ACHIEVE_DIGIT * 0.5f, ACHIEVE_DIGIT, ACHIEVE_DIGIT);
		m_AchieveChar[i]->SetUV((cell % 4) * 0.25f, (cell / 4) * 0.25f, 0.25f, 0.25f);
		m_AchieveChar[i]->SetAlpha(1.0f);

		x += step;
	}

	//---------- ランク(1.6 倍・透明 → 1 倍・不透明) ----------
	float rankRate = std::clamp((m_Time - RANK_START) / RANK_TIME, 0.0f, 1.0f);
	if (rankRate > 0.0f)
	{
		float scale = RANK_POP_SCALE + (1.0f - RANK_POP_SCALE) * rankRate;	// 1.6 → 1.0
		float w = m_RankWidth * scale;
		float h = m_RankHeight * scale;
		m_Rank->SetRect(RING_CX - w * 0.5f, RANK_CY - h * 0.5f, w, h);		// 真ん中を動かさずに大きさだけ変える
		m_Rank->SetAlpha(rankRate);

		if (!m_RankShown)
		{
			m_RankShown = true;
			m_RankSE->Play();		// 出始めた瞬間に1回だけ鳴らす
		}
	}

	//---------- バッジ(透明 → 不透明) ----------
	float badgeRate = std::clamp((m_Time - BADGE_START) / BADGE_TIME, 0.0f, 1.0f);
	for (Polygon2D* p : m_Badge)
	{
		p->SetAlpha(badgeRate);
	}
}
//==============================================================================
//描画処理
//==============================================================================
