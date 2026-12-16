/*==============================================================================

[ResultJudgePanel.cpp]
														Author :Watanabe Retsu
														Date   :2026/12/16
--------------------------------------------------------------------------------

==============================================================================*/

//==============================================================================
//インクルード
//==============================================================================
#include "main.h"
#include "Manager.h"
#include "Input.h"
#include "ResultJudgePanel.h"
#include "Polygon2D.h"
#include "GameSession.h"
#include "Audio.h"
#include <cstring>
#include "Judge.h"		// WINDOW_PERFECT
#include <algorithm>	// std::max
#include <cmath>		// std::fabs

//==============================================================================
//マクロ宣言
//==============================================================================
// 判定の欄(画面の左)
#define PANEL_X          (60.0f)	// 後ろの暗い板
#define PANEL_Y          (260.0f)
#define PANEL_W          (690.0f)
#define PANEL_H          (480.0f)
#define ROW_LEFT         (90.0f)	// 判定の文字の左端(見た目の左端)
#define ROW_RIGHT        (700.0f)	// 数字の右端
#define ROW_TOP_CY       (320.0f)	// 1行目(PERFECT)の中心の y
#define ROW_PITCH        (62.0f)	// 行の間隔
#define ROW_DIGIT        (56.0f)	// 判定の数の、数字1マスの大きさ
#define LABEL_MARGIN     (7.0f)		// 判定の文字画像の、縁取り用の透明な余白
#define COMBO_LABEL_Y    (650.0f)	// 「MAX COMBO」の上端
#define COMBO_NUMBER_CY  (722.0f)	// MAX COMBO の数字の中心の y
#define DIGIT_STEP_RATE  (0.525f)	// 数字1文字の送り幅(マスに対する割合)

// 切り替えの矢印(欄の右上)
#define PAGE_BUTTON_X    (704.0f)
#define PAGE_BUTTON_Y    (268.0f)
#define PAGE_BUTTON_SIZE (32.0f)
#define PAGE_BUTTON_HIT  (12.0f)	// クリックの当たりを、見た目より上下左右これだけ広げる

// 詳細ページ
#define DETAIL_LABEL_Y   (285.0f)	// 「FAST / SLOW」「AVG OFFSET」の上端
#define OFFSET_X         (420.0f)	// 「AVG OFFSET」の左端
#define TIMING_LABEL_Y   (430.0f)	// 「TIMING」の上端
#define GRAPH_BASE_Y     (695.0f)	// グラフの横線の位置
#define GRAPH_HEIGHT     (200.0f)	// 一番高い棒の高さ
#define AXIS_DIGIT       (32.0f)	// 軸の数字の大きさ
#define DETAIL_NUMBER_CY (365.0f)	// FAST / SLOW と AVG OFFSET の数字の中心の y
#define DETAIL_DIGIT     (64.0f)	// その数字1マスの大きさ
#define NARROW_STEP_RATE (0.25f)	// 「.」の送り幅(マスに対する割合)
#define SLOW_X           (ROW_LEFT + 150.0f)	// SLOW の数字の左端(FAST が4桁でも重ならない位置)
#define OFFSET_RIGHT     (OFFSET_X + 150.0f)	// AVG OFFSET の数字の右端(この右に「ms」)
#define GRAPH_BAR_GAP    (4.0f)		// 棒と棒のすき間
#define GRAPH_MIN_HEIGHT (2.0f)		// 0回の箱も、この高さの棒を出す
//==============================================================================
//グローバル変数
//==============================================================================
static const XMFLOAT4 COLOR_SELECTED = { 0.949f, 0.941f, 0.980f, 1.0f };	// #F2F0FA
static const XMFLOAT4 COLOR_NORMAL = { 0.541f, 0.525f, 0.659f, 1.0f };	// #8A86A8
static const XMFLOAT4 COLOR_ACCENT = { 0.435f, 0.890f, 1.0f,   1.0f };	// #6FE3FF FAST・PERFECT の棒(水色)
static const XMFLOAT4 COLOR_SLOW   = { 1.0f,   0.471f, 0.667f, 1.0f };	// #FF78AA SLOW(ピンク)
static const XMFLOAT4 COLOR_BAR    = { 0.486f, 0.424f, 1.0f,   1.0f };	// #7C6CFF グラフの棒(紫)

//==============================================================================
//プロトタイプ宣言
//==============================================================================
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
//初期化
//==============================================================================
void ResultJudgePanel::Init()
{
	const PlayResult& result = GameSession::result;
	char text[16];

	const WCHAR* WHITE = L"asset\\texture\\00_Common\\icon\\white_square.png";
	const WCHAR* NUMBER = L"asset\\texture\\00_Common\\number_atlas_512.png";

	//切り替えの音
	GameObject* sound = Manager::AddGameObject<GameObject>();
	m_SelectSE = sound->AddComponent< Audio >();
	m_SelectSE->Load("asset\\audio\\se\\se_select.wav", Audio::TYPE_SE);

	m_Page = PAGE_JUDGE;
	m_Time = 0.0f;
	for (int p = 0; p < PAGE_MAX; p++)
	{
		m_PageParts[p].clear();
	}

	//後ろの暗い板(どちらのページでも出すので、ページには入れない)
	Polygon2D* panel = Manager::AddGameObject<Polygon2D>();
	panel->Init(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, WHITE);
	panel->SetColor(XMFLOAT4(0.059f, 0.051f, 0.125f, 0.6f));	// #0F0D20 を半透明に

	//==========================================================
	//判定ページ
	//==========================================================
	const int JUDGE_NUM = 5;
	const WCHAR* judgeFile[JUDGE_NUM] = {
		L"asset\\texture\\03_Result\\text\\label_perfect.png",
		L"asset\\texture\\03_Result\\text\\label_great.png",
		L"asset\\texture\\03_Result\\text\\label_good.png",
		L"asset\\texture\\03_Result\\text\\label_bad.png",
		L"asset\\texture\\03_Result\\text\\label_miss.png" };
	const float judgeWidth[JUDGE_NUM] = { 147.0f, 113.0f, 104.0f, 83.0f, 93.0f };
	const float judgeHeight[JUDGE_NUM] = { 65.0f, 65.0f, 65.0f, 65.0f, 66.0f };
	const int   judgeCount[JUDGE_NUM] = { result.perfect, result.great, result.good, result.bad, result.miss };

	float rowStep = ROW_DIGIT * DIGIT_STEP_RATE;	// 判定の数の1文字の送り幅

	for (int i = 0; i < JUDGE_NUM; i++)
	{
		float cy = ROW_TOP_CY + ROW_PITCH * i;	// この行の真ん中の y

		//判定の文字(透明な余白の分だけ左にずらして、見た目の左端を ROW_LEFT にそろえる)
		Polygon2D* label = Manager::AddGameObject<Polygon2D>();
		label->Init(ROW_LEFT - LABEL_MARGIN, cy - judgeHeight[i] * 0.5f, judgeWidth[i], judgeHeight[i], judgeFile[i]);
		m_PageParts[PAGE_JUDGE].push_back({ label, label->GetColor().w });

		//数(右そろえ。数字だけなので、幅は「送り幅 × 文字数」)
		sprintf_s(text, "%d", judgeCount[i]);
		int   len = (int)strlen(text);
		float left = ROW_RIGHT - rowStep * len;
		for (int k = 0; k < len; k++)
		{
			int   cell = AtlasCell(text[k]);
			float centerX = left + rowStep * k + rowStep * 0.5f;

			Polygon2D* c = Manager::AddGameObject<Polygon2D>();
			c->Init(centerX - ROW_DIGIT * 0.5f, cy - ROW_DIGIT * 0.5f, ROW_DIGIT, ROW_DIGIT, NUMBER);
			c->SetUV((cell % 4) * 0.25f, (cell / 4) * 0.25f, 0.25f, 0.25f);
			c->SetColor(COLOR_SELECTED);
			m_PageParts[PAGE_JUDGE].push_back({ c, c->GetColor().w });
		}

		//行の下の区切り線
		Polygon2D* line = Manager::AddGameObject<Polygon2D>();
		line->Init(ROW_LEFT, cy + ROW_PITCH * 0.5f - 1.0f, ROW_RIGHT - ROW_LEFT, 2.0f, WHITE);
		line->SetColor(XMFLOAT4(0.541f, 0.525f, 0.659f, 0.25f));	// #8A86A8 をうすく
		m_PageParts[PAGE_JUDGE].push_back({ line, line->GetColor().w });
	}

	//MAX COMBO の見出し
	Polygon2D* comboLabel = Manager::AddGameObject<Polygon2D>();
	comboLabel->Init(ROW_LEFT, COMBO_LABEL_Y, 149.0f, 38.0f, L"asset\\texture\\03_Result\\text\\max_combo.png");
	comboLabel->SetColor(COLOR_NORMAL);
	m_PageParts[PAGE_JUDGE].push_back({ comboLabel, comboLabel->GetColor().w });

	//MAX COMBO の数(左そろえ。左端は ROW_LEFT)
	sprintf_s(text, "%d", result.maxCombo);
	int comboLen = (int)strlen(text);
	for (int k = 0; k < comboLen; k++)
	{
		int   cell = AtlasCell(text[k]);
		float centerX = ROW_LEFT + rowStep * k + rowStep * 0.5f;

		Polygon2D* c = Manager::AddGameObject<Polygon2D>();
		c->Init(centerX - ROW_DIGIT * 0.5f, COMBO_NUMBER_CY - ROW_DIGIT * 0.5f, ROW_DIGIT, ROW_DIGIT, NUMBER);
		c->SetUV((cell % 4) * 0.25f, (cell / 4) * 0.25f, 0.25f, 0.25f);
		c->SetColor(COLOR_SELECTED);
		m_PageParts[PAGE_JUDGE].push_back({ c, c->GetColor().w });
	}

	//==========================================================
	//詳細ページ(今は見出しとグラフの軸だけ)
	//==========================================================
	Polygon2D* fastSlowLabel = Manager::AddGameObject<Polygon2D>();
	fastSlowLabel->Init(ROW_LEFT, DETAIL_LABEL_Y, 162.0f, 38.0f, L"asset\\texture\\03_Result\\text\\fast_slow.png");
	fastSlowLabel->SetColor(COLOR_NORMAL);
	m_PageParts[PAGE_DETAIL].push_back({ fastSlowLabel, fastSlowLabel->GetColor().w });

	Polygon2D* offsetLabel = Manager::AddGameObject<Polygon2D>();
	offsetLabel->Init(OFFSET_X, DETAIL_LABEL_Y + 1.0f, 152.0f, 36.0f, L"asset\\texture\\03_Result\\text\\avg_offset.png");
	offsetLabel->SetColor(COLOR_NORMAL);
	m_PageParts[PAGE_DETAIL].push_back({ offsetLabel, offsetLabel->GetColor().w });

	Polygon2D* timingLabel = Manager::AddGameObject<Polygon2D>();
	timingLabel->Init(ROW_LEFT, TIMING_LABEL_Y, 92.0f, 38.0f, L"asset\\texture\\03_Result\\text\\timing.png");
	timingLabel->SetColor(COLOR_NORMAL);
	m_PageParts[PAGE_DETAIL].push_back({ timingLabel, timingLabel->GetColor().w });

	//グラフの横線
	Polygon2D* graphBase = Manager::AddGameObject<Polygon2D>();
	graphBase->Init(ROW_LEFT, GRAPH_BASE_Y, ROW_RIGHT - ROW_LEFT, 2.0f, WHITE);
	graphBase->SetColor(XMFLOAT4(0.541f, 0.525f, 0.659f, 0.5f));
	m_PageParts[PAGE_DETAIL].push_back({ graphBase, graphBase->GetColor().w });

	//グラフの真ん中の縦線(ずれ 0ms の位置)
	float graphCenterX = (ROW_LEFT + ROW_RIGHT) * 0.5f;
	Polygon2D* graphCenter = Manager::AddGameObject<Polygon2D>();
	graphCenter->Init(graphCenterX - 1.0f, GRAPH_BASE_Y - GRAPH_HEIGHT - 10.0f, 2.0f, GRAPH_HEIGHT + 10.0f, WHITE);
	graphCenter->SetColor(XMFLOAT4(0.949f, 0.941f, 0.980f, 0.35f));
	m_PageParts[PAGE_DETAIL].push_back({ graphCenter, graphCenter->GetColor().w });

	//軸の数字(左端 -133 は左そろえ、真ん中 0 は真ん中、右端 +133 は右そろえ)
	const char* axisText[3] = { "-133", "0", "+133" };
	const float axisX[3] = { ROW_LEFT, graphCenterX, ROW_RIGHT };
	const float axisAlign[3] = { 0.0f, 0.5f, 1.0f };
	float axisStep = AXIS_DIGIT * DIGIT_STEP_RATE;
	float axisCY = GRAPH_BASE_Y + 24.0f;

	for (int a = 0; a < 3; a++)
	{
		int   len = (int)strlen(axisText[a]);
		float left = axisX[a] - axisStep * len * axisAlign[a];
		for (int k = 0; k < len; k++)
		{
			int   cell = AtlasCell(axisText[a][k]);
			float centerX = left + axisStep * k + axisStep * 0.5f;

			Polygon2D* c = Manager::AddGameObject<Polygon2D>();
			c->Init(centerX - AXIS_DIGIT * 0.5f, axisCY - AXIS_DIGIT * 0.5f, AXIS_DIGIT, AXIS_DIGIT, NUMBER);
			c->SetUV((cell % 4) * 0.25f, (cell / 4) * 0.25f, 0.25f, 0.25f);
			c->SetColor(COLOR_NORMAL);
			m_PageParts[PAGE_DETAIL].push_back({ c, c->GetColor().w });
		}
	}

	//==========================================================
	//詳細ページの数字とグラフ
	//==========================================================
	float detailStep = DETAIL_DIGIT * DIGIT_STEP_RATE;		// 数字1文字の送り幅
	float detailNarrow = DETAIL_DIGIT * NARROW_STEP_RATE;	// 「.」の送り幅

	//---------- FAST(水色)と SLOW(ピンク)。どちらも左そろえ ----------
	const int   fsValue[2] = { result.fast, result.slow };
	const float fsLeft[2]  = { ROW_LEFT, SLOW_X };
	const XMFLOAT4 fsColor[2] = { COLOR_ACCENT, COLOR_SLOW };

	for (int f = 0; f < 2; f++)
	{
		sprintf_s(text, "%d", fsValue[f]);
		int len = (int)strlen(text);
		for (int k = 0; k < len; k++)
		{
			int   cell = AtlasCell(text[k]);
			float centerX = fsLeft[f] + detailStep * k + detailStep * 0.5f;

			Polygon2D* c = Manager::AddGameObject<Polygon2D>();
			c->Init(centerX - DETAIL_DIGIT * 0.5f, DETAIL_NUMBER_CY - DETAIL_DIGIT * 0.5f, DETAIL_DIGIT, DETAIL_DIGIT, NUMBER);
			c->SetUV((cell % 4) * 0.25f, (cell / 4) * 0.25f, 0.25f, 0.25f);
			c->SetColor(fsColor[f]);
			m_PageParts[PAGE_DETAIL].push_back({ c, c->GetColor().w });
		}
	}

	//---------- AVG OFFSET(符号つき・小数1桁。右そろえにして、すぐ右に「ms」) ----------
	sprintf_s(text, "%+.1f", result.avgOffsetMs);
	int offsetLen = (int)strlen(text);

	//全体の幅を測る(「.」だけ細い)
	float offsetWidth = 0.0f;
	for (int k = 0; k < offsetLen; k++)
	{
		if (text[k] == '.')
		{
			offsetWidth += detailNarrow;
		}
		else
		{
			offsetWidth += detailStep;
		}
	}

	//右端が OFFSET_RIGHT に来るように、左端から1文字ずつ置く
	float offsetX = OFFSET_RIGHT - offsetWidth;
	for (int k = 0; k < offsetLen; k++)
	{
		float step = detailStep;
		if (text[k] == '.')
		{
			step = detailNarrow;
		}

		int   cell = AtlasCell(text[k]);
		float centerX = offsetX + step * 0.5f;

		Polygon2D* c = Manager::AddGameObject<Polygon2D>();
		c->Init(centerX - DETAIL_DIGIT * 0.5f, DETAIL_NUMBER_CY - DETAIL_DIGIT * 0.5f, DETAIL_DIGIT, DETAIL_DIGIT, NUMBER);
		c->SetUV((cell % 4) * 0.25f, (cell / 4) * 0.25f, 0.25f, 0.25f);
		c->SetColor(COLOR_SELECTED);
		m_PageParts[PAGE_DETAIL].push_back({ c, c->GetColor().w });

		offsetX += step;
	}

	//「ms」
	Polygon2D* msLabel = Manager::AddGameObject<Polygon2D>();
	msLabel->Init(OFFSET_RIGHT + 6.0f, DETAIL_NUMBER_CY - 8.0f, 42.0f, 36.0f, L"asset\\texture\\03_Result\\text\\ms.png");
	msLabel->SetColor(COLOR_NORMAL);
	m_PageParts[PAGE_DETAIL].push_back({ msLabel, msLabel->GetColor().w });

	//---------- TIMING のグラフ ----------
	//一番多い箱の数を探す(その箱がちょうど GRAPH_HEIGHT の高さになるようにそろえるため)
	int maxCount = 0;
	for (int i = 0; i < PlayResult::TIMING_BINS; i++)
	{
		maxCount = std::max(maxCount, result.timing[i]);
	}

	float barStep = (ROW_RIGHT - ROW_LEFT) / PlayResult::TIMING_BINS;	// 棒1本ぶんの幅(すき間こみ)
	for (int i = 0; i < PlayResult::TIMING_BINS; i++)
	{
		//高さ(一番多い箱を 1.0 としたときの割合 × GRAPH_HEIGHT)
		float rate = 0.0f;
		if (maxCount > 0)
		{
			rate = (float)result.timing[i] / maxCount;
		}
		float height = std::max(GRAPH_HEIGHT * rate, GRAPH_MIN_HEIGHT);

		//この箱の真ん中のずれ(ms)。0 番は -130ms、13 番は 0ms、26 番は +130ms
		double centerMs = PlayResult::TIMING_LEFT_MS + PlayResult::TIMING_BIN_MS * (i + 0.5);

		//棒(下端を GRAPH_BASE_Y にそろえて、上に伸ばす)
		Polygon2D* bar = Manager::AddGameObject<Polygon2D>();
		bar->Init(ROW_LEFT + barStep * i + GRAPH_BAR_GAP * 0.5f, GRAPH_BASE_Y - height,
			barStep - GRAPH_BAR_GAP, height, WHITE);

		//PERFECT の範囲の箱は水色、外は紫
		if (std::fabs(centerMs) <= WINDOW_PERFECT * 1000.0)
		{
			bar->SetColor(COLOR_ACCENT);
		}
		else
		{
			bar->SetColor(COLOR_BAR);
		}
		m_PageParts[PAGE_DETAIL].push_back({ bar, bar->GetColor().w });
	}

	//==========================================================
	//切り替えの矢印(判定ページは ▶、詳細ページは ◀。同じ場所に重ねる)
	//==========================================================
	Polygon2D* arrowRight = Manager::AddGameObject<Polygon2D>();
	arrowRight->Init(PAGE_BUTTON_X, PAGE_BUTTON_Y, PAGE_BUTTON_SIZE, PAGE_BUTTON_SIZE, L"asset\\texture\\03_Result\\icon\\arrow_right.png");
	m_PageParts[PAGE_JUDGE].push_back({ arrowRight, arrowRight->GetColor().w });

	Polygon2D* arrowLeft = Manager::AddGameObject<Polygon2D>();
	arrowLeft->Init(PAGE_BUTTON_X, PAGE_BUTTON_Y, PAGE_BUTTON_SIZE, PAGE_BUTTON_SIZE, L"asset\\texture\\03_Result\\icon\\arrow_left.png");
	m_PageParts[PAGE_DETAIL].push_back({ arrowLeft, arrowLeft->GetColor().w });
}

//==============================================================================
//更新
//==============================================================================
void ResultJudgePanel::Update()
{
	m_Time += Manager::GetDeltaTime();

	//今のページの部品だけ見せて、ほかのページの部品は透明にする
	for (int p = 0; p < PAGE_MAX; p++)
	{
		for (PagePart& part : m_PageParts[p])
		{
			if (p == m_Page)
			{
				part.polygon->SetAlpha(part.alpha);
			}
			else
			{
				part.polygon->SetAlpha(0.0f);
			}
		}
	}

	//最初の少しのあいだは受け付けない(ゲームの最後の打鍵で切り替えないように)
	if (m_Time < 0.5f)
	{
		return;
	}

	//矢印をクリックしたか
	bool clickArrow = false;
	if (Input::GetMouseTrigger(Input::MOUSE_LEFT))
	{
		int mx = Input::GetMouseX();
		int my = Input::GetMouseY();
		if (mx >= PAGE_BUTTON_X - PAGE_BUTTON_HIT && mx <= PAGE_BUTTON_X + PAGE_BUTTON_SIZE + PAGE_BUTTON_HIT &&
			my >= PAGE_BUTTON_Y - PAGE_BUTTON_HIT && my <= PAGE_BUTTON_Y + PAGE_BUTTON_SIZE + PAGE_BUTTON_HIT)
		{
			clickArrow = true;
		}
	}

	//Tab か、矢印のクリックでページを切り替える
	if (Input::GetKeyTrigger(VK_TAB) || clickArrow)
	{
		m_Page = (m_Page + 1) % PAGE_MAX;	// 次のページへ(最後の次は最初に戻る)
		m_SelectSE->Play();
	}
}