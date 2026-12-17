#include "main.h"
#include "Manager.h"
#include "Input.h"
#include "ResultScene.h"
#include "Polygon2D.h"
#include "SelectScene.h"
#include "GameScene.h"
#include "ResultSongInfo.h"
#include "ResultAchievement.h"
#include "ResultJudgePanel.h"
#include "Audio.h"
#include "Fade.h"
//==============================================================================
//マクロ宣言
//==============================================================================
#define FADE_TIME   (0.5f)		// フェードにかける時間(秒)

// 下のメニュー(RETRY / SELECT)
#define MENU_X      (1233.0f)	// 英語の文字の左端
#define MENU_Y      (840.0f)	// RETRY の上端
#define MENU_PITCH  (84.0f)		// 項目の間隔
#define SUB_GAP     (24.0f)		// 英語の右端から日本語までの間

#define CURSOR_X    (1188.0f)	// 選択中の帯
#define CURSOR_Y    (MENU_Y - 9.0f)
#define CURSOR_W    (660.0f)
#define CURSOR_H    (72.0f)
//==============================================================================
//グローバル変数
//==============================================================================
static const XMFLOAT4 COLOR_SELECTED = { 0.949f, 0.941f, 0.980f, 1.0f };	// #F2F0FA 選択中
static const XMFLOAT4 COLOR_NORMAL = { 0.541f, 0.525f, 0.659f, 1.0f };	// #8A86A8 選択していない
static const XMFLOAT4 COLOR_ACCENT = { 0.435f, 0.890f, 1.0f,   1.0f };	// #6FE3FF 強調(水色)
static const XMFLOAT4 COLOR_CURSOR = { 0.486f, 0.424f, 1.0f,   0.25f };	// 帯のうす紫(半透明)

void ResultScene::Init()
{
	m_Time = 0.0f;
	m_Select = MENU_RETRY;

	//背景
	Manager::AddGameObject<Polygon2D>()->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, L"asset\\texture\\00_Common\\TitleBG.png");

	//効果音
	GameObject* sound = Manager::AddGameObject<GameObject>();
	m_SelectSE = sound->AddComponent< Audio >();
	m_SelectSE->Load("asset\\audio\\se\\se_select.wav", Audio::TYPE_SE);
	m_DecideSE = sound->AddComponent< Audio >();
	m_DecideSE->Load("asset\\audio\\se\\se_click.wav", Audio::TYPE_SE);

	//選択中の帯と線(文字より先に足して、文字の下に描かれるようにする)
	m_Cursor = Manager::AddGameObject<Polygon2D>();
	m_Cursor->Init(CURSOR_X, CURSOR_Y, CURSOR_W, CURSOR_H, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Cursor->SetColor(COLOR_CURSOR);
	m_Cursor->SetGradientAlpha(1.0f, 0.0f);		// 左はそのまま、右端で消える

	m_CursorLine = Manager::AddGameObject<Polygon2D>();
	m_CursorLine->Init(CURSOR_X + 12.0f, MENU_Y + 3.0f, 6.0f, 48.0f, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_CursorLine->SetColor(COLOR_ACCENT);

	//項目ごとの画像と大きさ(画像の元のピクセル数)
	const WCHAR* textFile[MENU_MAX] = {
		L"asset\\texture\\02_Play\\text\\retry.png",
		L"asset\\texture\\02_Play\\text\\select.png" };
	const float textWidth[MENU_MAX] = { 147.0f, 171.0f };

	const WCHAR* subFile[MENU_MAX] = {
		L"asset\\texture\\03_Result\\text\\again.png",
		L"asset\\texture\\03_Result\\text\\to_select.png" };
	const float subWidth[MENU_MAX] = { 92.0f, 72.0f };

	for (int i = 0; i < MENU_MAX; i++)
	{
		float y = MENU_Y + MENU_PITCH * i;

		m_MenuText[i] = Manager::AddGameObject<Polygon2D>();
		m_MenuText[i]->Init(MENU_X, y, textWidth[i], 60.0f, textFile[i]);

		//日本語は英語の右に置き、高さの真ん中をそろえる(60 と 39 の差の半分だけ下げる)
		m_MenuSub[i] = Manager::AddGameObject<Polygon2D>();
		m_MenuSub[i]->Init(MENU_X + textWidth[i] + SUB_GAP, y + (60.0f - 39.0f) * 0.5f, subWidth[i], 39.0f, subFile[i]);
	}

	UpdateMenuLook();

	//キーガイド(画面下)の区切り線
	Polygon2D* guideLine = Manager::AddGameObject<Polygon2D>();
	guideLine->Init(0.0f, 1002.0f, SCREEN_WIDTH, 2.0f, L"asset\\texture\\00_Common\\icon\\white_square.png");
	guideLine->SetColor(XMFLOAT4(0.541f, 0.525f, 0.659f, 0.3f));	// #8A86A8 をうすく

	//「Click 決定」(タイトルと同じ画像)
	Polygon2D* guide = Manager::AddGameObject<Polygon2D>();
	guide->Init(66.0f, 1005.0f, 150.0f, 78.0f, L"asset\\texture\\00_Common\\keyguide\\kg_click_decide.png");
	guide->SetColor(COLOR_NORMAL);

	//「Tab タブ切替」
	Polygon2D* guideTab = Manager::AddGameObject<Polygon2D>();
	guideTab->Init(66.0f + 150.0f + 30.0f, 1005.0f, 180.0f, 78.0f, L"asset\\texture\\03_Result\\keyguide\\kg_tab_switch.png");
	guideTab->SetColor(COLOR_NORMAL);

	//左上の「RESULT」
	Polygon2D* label = Manager::AddGameObject<Polygon2D>();
	label->Init(72.0f, 54.0f, 98.0f, 38.0f, L"asset\\texture\\03_Result\\text\\result.png");
	label->SetColor(COLOR_NORMAL);

	Manager::AddGameObject<ResultSongInfo>();
	Manager::AddGameObject<ResultAchievement>();
	Manager::AddGameObject<ResultJudgePanel>();

	//フェード用の黒い板(一番最後に足して、全部の上に描く)
	m_Fade = Manager::AddGameObject<Polygon2D>();
	m_Fade->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Fade->SetColor(XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f));	// 真っ黒・不透明から始める
	m_FadeTime = 0.0f;
	m_IsLeaving = false;
}

void ResultScene::Uninit()
{
}

void ResultScene::Update()
{
	m_Time += Manager::GetDeltaTime();

	//フェード
	m_FadeTime += Manager::GetDeltaTime();
	float t = std::min(m_FadeTime / FADE_TIME, 1.0f);	// 0 → 1 に進む割合
	if (m_IsLeaving)
	{
		if (!Fade::IsActive())		// 六角形で出ていくときは、黒くしない
		{
			m_Fade->SetAlpha(t);
		}
	}
	else
	{
		m_Fade->SetAlpha(1.0f - t);		// 入ってきたとき：だんだん透明に
	}

	//出ていく途中は操作を受け付けない(Enter の2回押しで2回切り替えないように)
	if (m_IsLeaving)
	{
		return;
	}

	//少し待ってから受け付ける(ゲームの最後の打鍵で飛ばしてしまわないように)
	if (m_Time < 0.5f)
	{
		return;
	}

	//マウスが乗っている項目を選択中にする
	int hover = HitMenu(Input::GetMouseX(), Input::GetMouseY());
	if (hover >= 0 && hover != m_Select)
	{
		m_Select = hover;
		UpdateMenuLook();
		m_SelectSE->Play();
	}

	//左クリックで決定(項目の上でクリックしたときだけ)
	if (Input::GetMouseTrigger(Input::MOUSE_LEFT))
	{
		int hit = HitMenu(Input::GetMouseX(), Input::GetMouseY());
		if (hit >= 0)
		{
			m_Select = hit;		// クリックした項目を選択中にしてから決定する
			UpdateMenuLook();
			Decide();
		}
	}
}

void ResultScene::Draw()
{
}

//==============================================================================
//選択に合わせて色と帯の位置を変える
//==============================================================================
void ResultScene::UpdateMenuLook()
{
	for (int i = 0; i < MENU_MAX; i++)
	{
		if (i == m_Select)
		{
			m_MenuText[i]->SetColor(COLOR_SELECTED);	// 英語は白
			m_MenuSub[i]->SetColor(COLOR_ACCENT);		// 日本語は水色
		}
		else
		{
			m_MenuText[i]->SetColor(COLOR_NORMAL);
			m_MenuSub[i]->SetColor(COLOR_NORMAL);
		}
	}

	//帯と線を選んでいる行へ動かす(Init で置いた RETRY の行からのずらし量)
	Vector3 offset(0.0f, MENU_PITCH * m_Select, 0.0f);
	m_Cursor->SetPosition(offset);
	m_CursorLine->SetPosition(offset);
}

//==============================================================================
//選んでいる項目で決定する
//==============================================================================
void ResultScene::Decide()
{
	m_DecideSE->Play();

	switch (m_Select)
	{
		case MENU_RETRY:
			Fade::Start();
			Manager::ChangeScene<GameScene>(Fade::COVER_TIME);
			break;

		case MENU_SELECT:
			Fade::Start();
			Manager::ChangeScene<SelectScene>(Fade::COVER_TIME);
			break;
	}

	m_IsLeaving = true;
	m_FadeTime = 0.0f;		// フェードアウトを 0 秒から始める
}

//==============================================================================
//(x, y) にある項目の番号を返す。どれにも当たらなければ -1
//==============================================================================
int ResultScene::HitMenu(int x, int y)
{
	for (int i = 0; i < MENU_MAX; i++)
	{
		float left = CURSOR_X;
		float top = CURSOR_Y + MENU_PITCH * i;	// i 行目の帯の上端
		float right = left + CURSOR_W;
		float bottom = top + CURSOR_H;

		if (x >= left && x < right && y >= top && y < bottom)
		{
			return i;	// i 番目の項目に当たった
		}
	}

	return -1;			// どれにも当たらなかった
}