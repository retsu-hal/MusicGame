/*==============================================================================

[TitleScene.cpp]
														Author :Watanabe Retsu
														Date   :2026/07/01
--------------------------------------------------------------------------------

==============================================================================*/

//==============================================================================
//インクルード
//==============================================================================
#include "main.h"
#include "Manager.h"
#include "Input.h"
#include "Polygon2D.h"
#include "TitleScene.h"
#include "SelectScene.h"
#include "SettingsScene.h"
#include "GameSession.h"
#include "TitleRing.h"
#include "TitleMusicWave.h"
#include "TitleShard.h"
#include "TitleSpark.h"
#include "TitleRay.h"
#include <algorithm>		
#include "audio.h"
#include "Fade.h"
//==============================================================================
//マクロ宣言
//==============================================================================

#define MENU_X     (208.0f)		// メニューの文字の左端
#define MENU_Y     (540.0f)			// 1つ目の項目の上端
#define MENU_PITCH (84.0f)		// 項目の間隔

// 選択中の帯(=クリックの当たり範囲)
#define CURSOR_X   (168.0f)
#define CURSOR_Y   (MENU_Y - 9.0f)
#define CURSOR_W   (660.0f)
#define CURSOR_H   (72.0f)

#define FADE_TIME  (0.5f)		// フェードにかける時間(秒)

#define TITLE_W      (650.0f)	// タイトル画像の大きさ(元のピクセル数)
#define TITLE_H      (179.0f)
#define TITLE_BASE   (127.0f)	// 文字の下の線(画像の上から)。大きさはここを中心に変える

//==============================================================================
//プロトタイプ宣言
//==============================================================================

//==============================================================================
//グローバル変数
//==============================================================================
static const XMFLOAT4 COLOR_SELECTED = { 0.949f, 0.941f, 0.980f, 1.0f };	// #F2F0FA 選択中
static const XMFLOAT4 COLOR_NORMAL = { 0.541f, 0.525f, 0.659f, 1.0f };	// #8A86A8 選択していない
static const XMFLOAT4 COLOR_ACCENT = { 0.435f, 0.890f, 1.0f,   1.0f };	// #6FE3FF 強調(水色)
static const XMFLOAT4 COLOR_CURSOR = { 0.486f, 0.424f, 1.0f,   0.25f };	// 帯のうす紫(半透明)
// 1文字ずつに切る位置(画像の x)。文字のすき間の透明な列
static const float LETTER_SLICE[TitleScene::TITLE_LETTERS + 1] = { 0.0f, 93.0f, 170.0f, 206.0f, 279.0f, 357.0f, 434.0f, 511.0f, 569.0f, 650.0f };
//同心円の設定(元の背景画像から測った半径)
//  半径    回る速さ  芯(px) にじみ(px) 尾の短さ 明るさ
static const float RING_DEF[TitleScene::RingCount][6] =
{
	{ 190.0f, -0.30f, 1.0f,  6.0f, 2.0f, 0.35f },		//1本目
	{ 205.0f,  0.20f, 1.0f,  6.0f, 3.0f, 0.40f },		//2本目
	{ 230.0f, -0.50f, 1.5f, 10.0f, 4.0f, 0.60f },	//3本目
	{ 250.0f,  0.40f, 2.5f, 16.0f, 6.0f, 0.90f },		//4本目
	{ 265.0f, -0.80f, 2.0f, 12.0f, 8.0f, 0.80f },	//5本目
	{ 285.0f,  0.15f, 1.0f,  8.0f, 2.0f, 0.45f },		//6本目
	{ 310.0f, -0.10f, 1.0f,  8.0f, 1.5f, 0.30f },		//7本目
};

//==============================================================================
//初期化処理
//==============================================================================
void TitleScene::Init()
{
	//効果音
	GameObject* sound = Manager::AddGameObject<GameObject>();
	m_SelectSE = sound->AddComponent<Audio>();
	m_SelectSE->Load("asset\\audio\\se\\se_select.wav", Audio::TYPE_SE);

	m_DecideSE = sound->AddComponent<Audio>();
	m_DecideSE->Load("asset\\audio\\se\\se_click.wav", Audio::TYPE_SE);

	m_BGM = sound->AddComponent<Audio>();
	m_BGM->Load("asset\\audio\\bgm\\bgm_title.wav", Audio::TYPE_MUSIC);
	m_BGM->SetVolume(0.3f);
	m_BGM->Play(true);	// ループ再生

	//背景
	Manager::AddGameObject<Polygon2D>()->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, L"asset\\texture\\00_Common\\TitleBG.png");
	//同心円のリング
	for (int i = 0; i < RingCount; i++)
	{
		RingParam p;	
		p.radius = RING_DEF[i][0];
		p.speed = RING_DEF[i][1];
		p.thickness = RING_DEF[i][2];
		p.glow = RING_DEF[i][3];
		p.tail = RING_DEF[i][4];
		p.alpha = RING_DEF[i][5];

		m_Ring[i] = Manager::AddGameObject<TitleRing>();
		m_Ring[i]->SetRingParam(p);
	}

	//波
	m_Wave = Manager::AddGameObject<TitleMusicWave>();

	//破片
	m_Shard = Manager::AddGameObject<TitleShard>();

	//光の粒
	m_Spark = Manager::AddGameObject<TitleSpark>();

	//光の筋
	m_Ray = Manager::AddGameObject<TitleRay>();

	//エンブレム
	m_Emblem = Manager::AddGameObject<Polygon2D>();
	m_Emblem->Init(350.0f, 170.0f, 1107.0f * 0.3f, 896.0f * 0.3f, L"asset\\texture\\01_Title\\logo.png");
	
	//タイトルロゴ「Re:sonare」(1文字ずつ別の板にする)
	for (int i = 0; i < TITLE_LETTERS; i++)
	{
		float x0 = LETTER_SLICE[i];
		float w = LETTER_SLICE[i + 1] - x0;

		m_Letter[i] = Manager::AddGameObject<Polygon2D>();
		m_Letter[i]->Init(m_Param.x + x0, m_Param.y, w, TITLE_H, L"asset\\texture\\01_Title\\text\\title_resonare.png");
		m_Letter[i]->SetUV(x0 / TITLE_W, 0.0f, w / TITLE_W, 1.0f);	// 画像のこの文字の部分だけ貼る
		m_Letter[i]->SetColor(XMFLOAT4(0.949f, 0.941f, 0.980f, 0.0f));	// 落ちてくるまでは見せない
		m_Letter[i]->SetPixelShader("shader\\logoPS.cso");

		m_LetterY[i].position = m_Param.drop;
		m_LetterY[i].velocity = 0.0f;
		m_LetterScale[i].position = 1.0f;
		m_LetterScale[i].velocity = 0.0f;
		m_LetterDropped[i] = false;
	}
	m_KickTime = 0.0f;		// 定期的に跳ねる時間を 0 から

	//メニュー
	m_Select = MENU_START;

	//選択中の帯と線
	m_Cursor = Manager::AddGameObject<Polygon2D>();
	m_Cursor->Init(CURSOR_X, CURSOR_Y, CURSOR_W, CURSOR_H, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Cursor->SetColor(COLOR_CURSOR);
	m_Cursor->SetGradientAlpha(1.0f, 0.0f);

	m_CursorLine = Manager::AddGameObject<Polygon2D>();
	m_CursorLine->Init(180.0f, MENU_Y + 3.0f, 6.0f, 48.0f, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_CursorLine->SetColor(COLOR_ACCENT);

	//メニューの文字
	const WCHAR* textFile[MENU_MAX] = {
		L"asset\\texture\\01_Title\\text\\start.png",
		L"asset\\texture\\01_Title\\text\\settings.png",	
		L"asset\\texture\\01_Title\\text\\exit.png" };
	const float textWidth[MENU_MAX] = { 143.0f, 214.0f, 104.0f };
	const float subWidth[MENU_MAX] = { 96.0f, 70.0f };
	const float subX[MENU_MAX] = { 367.0f, 329.0f };	

	for (int i = 0; i < MENU_MAX; i++)
	{
		float y = MENU_Y + MENU_PITCH * i;

		m_MenuText[i] = Manager::AddGameObject<Polygon2D>();
		m_MenuText[i]->Init(MENU_X, y, textWidth[i], 60.0f, textFile[i]);
	}

	//選択中の見た目にする
	UpdateMenuLook();

	//終了の確認ダイアログ
	m_ExitDialog.Init(m_SelectSE, m_DecideSE);

	//---------キーガイド(画面下)------------
	//区切り線
	m_GuideLine = Manager::AddGameObject<Polygon2D>();
	m_GuideLine->Init(0.0f, 1002.0f, SCREEN_WIDTH, 2.0f, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_GuideLine->SetColor(XMFLOAT4(0.541f, 0.525f, 0.659f, 0.3f));
	
	//キーの画像
	const int GUIDE_NUM = 2;
	const WCHAR* guideFile[GUIDE_NUM] = { L"asset\\texture\\00_Common\\keyguide\\kg_click_decide.png", L"asset\\texture\\00_Common\\keyguide\\kg_esc_exit.png" };
	const float guideWidth[GUIDE_NUM] = { 150.0f, 137.0f };

	float guideX = 66.0f;
	float escX = 0.0f;	
	for (int i = 0; i < GUIDE_NUM; i++)
	{
		Polygon2D* guide = Manager::AddGameObject<Polygon2D>();
		guide->Init(guideX, 1005.0f, guideWidth[i], 78.0f, guideFile[i]);
		guide->SetColor(COLOR_NORMAL);
		
		// 最初の1つが「Click 決定」
		if (i == 0)	m_GuideDecide = guide;

		if (i == GUIDE_NUM - 1)	// 最後の1つが「Esc 終了」
		{
			m_GuideEscExit = guide;
			escX = guideX;
		}

		guideX += guideWidth[i] + 30.0f;	// 次の画像は、今の画像の右端 + 30
	}

	//「Esc キャンセル」
	m_GuideEscCancel = Manager::AddGameObject<Polygon2D>();
	m_GuideEscCancel->Init(escX, 1005.0f, 204.0f, 78.0f, L"asset\\texture\\00_Common\\keyguide\\kg_esc_cancel.png");
	m_GuideEscCancel->SetColor(COLOR_NORMAL);

	SetEscGuide(false);

	//フェード用の黒い板
	m_Fade = Manager::AddGameObject<Polygon2D>();
	m_Fade->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Fade->SetColor(XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f));	// 真っ黒・不透明から始める
	m_FadeTime = 0.0f;
	m_IsLeaving = false;

	//出てくる演出の段取り(名前, 始まる秒, 長さ, 進み方)
	m_TimeLine.Clear();
	m_TimeLine.Add("open", 0.0f, 0.6f, Ease::Out);	// 黒の板を消す
	m_TimeLine.Add("emblem", 0.3f, 0.6f, Ease::Out);	// 左の丸いロゴ
	m_TimeLine.Add("spark", 0.4f, 1.5f);				// 光の粒
	m_TimeLine.Add("title", 0.6f, 0.6f);		// この 0.6 秒の間に 1 文字ずつ落とし始める
	m_TimeLine.Add("ring", 0.9f, 0.6f, Ease::Out);	// 光って回るリング
	m_TimeLine.Add("shard", 1.0f, 1.0f, Ease::Out);	// 破片
	m_TimeLine.Add("wave", 1.2f, 0.8f, Ease::Out);	// 横の波形
	m_TimeLine.Add("ray", 1.4f, 1.0f);		// 光の筋
	m_TimeLine.Add("menu0", 1.6f, 0.4f, Ease::Out);	// メニューは 0.1 秒ずつずらす
	m_TimeLine.Add("menu1", 1.7f, 0.4f, Ease::Out);
	m_TimeLine.Add("menu2", 1.8f, 0.4f, Ease::Out);
	m_TimeLine.Add("cursor", 2.1f, 0.3f, Ease::Out);	// 選択中の帯と線
	m_TimeLine.Add("guide", 2.2f, 0.4f);				// キーガイド
	m_IntroDone = false;

	UpdateTimeline();		// 0 秒の見た目にしておく(1 フレーム目に全部見えてしまうのを防ぐ)
}

//==============================================================================
//終了処理
//==============================================================================
void TitleScene::Uninit()
{

}

//==============================================================================
//更新処理
//==============================================================================
void TitleScene::Update()
{
	//出てくる演出
	m_TimeLine.Update(Manager::GetDeltaTime());
	UpdateTimeline();

	UpdateLetters(std::min(Manager::GetDeltaTime(), 1.0f / 30.0f));	// 重いフレームで飛びすぎないように

	//フェード
	if (m_IsLeaving)
	{
		m_FadeTime += Manager::GetDeltaTime();
		float t = std::min(m_FadeTime / FADE_TIME, 1.0f);
		if (!Fade::IsActive())		// 六角形で出ていくときは、黒くしない
		{
			m_Fade->SetAlpha(t);
		}
		return;
	}
	m_Fade->SetAlpha(1.0f - m_TimeLine.GetRate("open"));	// 入ってきたときは薄くする

	//出てくる途中は操作を受け付けない
	if (!m_IntroDone) return;
	
	//ロゴの光
	m_Time += Manager::GetDeltaTime();

	//終了確認を開いている間は、そちらだけ動かす
	if (m_ExitDialog.IsOpen())
	{
		ExitDialog::RESULT result = m_ExitDialog.Update();

		if (result == ExitDialog::RESULT_YES)
		{
			PostQuitMessage(0);		// ゲームを終了する
		}
		else if (result == ExitDialog::RESULT_NO)
		{
			SetEscGuide(false);		// キーガイドを「Esc 終了」に戻す
		}
		return;
	}

	//メニューの選択
	int hover = HitMenu(Input::GetMouseX(), Input::GetMouseY());
	if (hover >= 0 && hover != m_Select)
	{
		m_Select = hover;
		UpdateMenuLook();
		m_SelectSE->Play();
	}

	//決定
	if (Input::GetMouseTrigger(Input::MOUSE_LEFT))
	{
		int hit = HitMenu(Input::GetMouseX(), Input::GetMouseY());
		if (hit >= 0)
		{
			//クリックした項目を選択中にしてから決定する
			m_Select = hit;
			UpdateMenuLook();
			m_DecideSE->Play();

			switch (m_Select)
			{
				case MENU_START:
					Fade::Start();
					Manager::ChangeScene<SelectScene>(Fade::COVER_TIME);
					m_IsLeaving = true;
					m_FadeTime = 0.0f;	
					break;

				case MENU_SETTINGS:		
					Fade::Start();
					GameSession::settingsFromSelect = false;
					Manager::ChangeScene<SettingsScene>(Fade::COVER_TIME);
					m_IsLeaving = true;
					m_FadeTime = 0.0f;
					break;									

				case MENU_EXIT:
					OpenExitDialog();		// すぐ終了せず、確認を出す
					break;
			}
		}
	}

	//Esc で終了確認を開く
	if (Input::GetKeyTrigger(VK_ESCAPE))
	{
		OpenExitDialog();
	}



}

//==============================================================================
//描画処理
//==============================================================================
void TitleScene::Draw()
{

}

//==============================================================================
//メニューの見た目を選択に合わせる
//==============================================================================
void TitleScene::UpdateMenuLook()
{
	for (int i = 0; i < MENU_MAX; i++)
	{
		bool selected = (i == m_Select);
		if (selected)
			m_MenuText[i]->SetColor(COLOR_SELECTED);
		else
			m_MenuText[i]->SetColor(COLOR_NORMAL);
	}

	//帯と線を選んでいる行へ動かす(Init で置いた START の行からのずらし量)
	Vector3 offset(0.0f, MENU_PITCH * m_Select, 0.0f);
	m_Cursor->SetPosition(offset);
	m_CursorLine->SetPosition(offset);
}

//==============================================================================
//画面の (x, y) がどの項目の上にあるか調べる
//==============================================================================
int TitleScene::HitMenu(int x, int y)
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

//==============================================================================
//終了確認を開く
//==============================================================================
void TitleScene::OpenExitDialog()
{
	m_ExitDialog.Open();
	SetEscGuide(true);		// キーガイドを「Esc キャンセル」に
}

//==============================================================================
//キーガイドの Esc を切り替える
//==============================================================================
void TitleScene::SetEscGuide(bool cancel)
{
	if (cancel)
	{
		m_GuideEscExit->SetAlpha(0.0f);
		m_GuideEscCancel->SetAlpha(1.0f);
	}
	else
	{
		m_GuideEscExit->SetAlpha(1.0f);
		m_GuideEscCancel->SetAlpha(0.0f);
	}
}

//==============================================================================
//出てくる演出の見た目を Timeline の値に合わせる
//==============================================================================
void TitleScene::UpdateTimeline()
{
	if (m_IntroDone)
	{
		return;		// 終わったあとは触らない(Esc のキーガイド切り替えとぶつからないように)
	}

	m_Emblem->SetAlpha(m_TimeLine.GetRate("emblem"));
	
	//リング
	float ring = m_TimeLine.GetRate("ring");
	for (int i = 0; i < RingCount; i++)
	{
		//i 番目は (i / 本数) だけ遅れて始まる。全部の輪が 0→1 になるのは ring = 1 のとき
		float start = (float)i / RingCount * 0.5f;
		float f = (ring - start) / (1.0f - start);
		if (f < 0.0f) { f = 0.0f; }
		m_Ring[i]->SetFade(f);
	}

	//波
	m_Wave->SetFade(m_TimeLine.GetRate("wave"));

	//破片
	m_Shard->SetFade(m_TimeLine.GetRate("shard"));

	//光の粒
	m_Spark->SetFade(m_TimeLine.GetRate("spark"));

	//光の筋
	m_Ray->SetFade(m_TimeLine.GetRate("ray"));

	//メニュー: 左から 60px スライドしながら出てくる
	const char* menuClip[MENU_MAX] = { "menu0", "menu1", "menu2" };
	for (int i = 0; i < MENU_MAX; i++)
	{
		float r = m_TimeLine.GetRate(menuClip[i]);
		m_MenuText[i]->SetPosition(Vector3(-60.0f * (1.0f - r), 0.0f, 0.0f));
		m_MenuText[i]->SetAlpha(r);
	}

	//帯と線
	float c = m_TimeLine.GetRate("cursor");
	m_Cursor->SetAlpha(COLOR_CURSOR.w * c);		// 帯はもともと 0.25 の半透明
	m_CursorLine->SetAlpha(c);

	//キーガイド
	float g = m_TimeLine.GetRate("guide");
	m_GuideLine->SetAlpha(0.3f * g);				// 区切り線はもともと 0.3
	m_GuideDecide->SetAlpha(g);
	m_GuideEscExit->SetAlpha(g);

	m_IntroDone = m_TimeLine.IsFinished();			// 最後のフレームも値を入れてから終わりにする
}

//==============================================================================
//タイトル文字のバネ
//==============================================================================
void TitleScene::UpdateLetters(float dt)
{
	float rate = m_TimeLine.GetRate("title");		// 0 → 1 の間に、1文字ずつ順番が来る

	//定期的に跳ねさせる(出てくる演出が終わってから)
	float prev = m_KickTime;						// このフレームの前の時間
	if (m_IntroDone)
	{
		m_KickTime += dt;
	}

	for (int i = 0; i < TITLE_LETTERS; i++)
	{
		//まだ順番が来ていない文字は待つ
		if (!m_LetterDropped[i])
		{
			if (rate <= (float)i / TITLE_LETTERS)
			{
				continue;
			}
			m_LetterDropped[i] = true;
			m_LetterScale[i].position = 1.3f;		// 落とした瞬間は少し大きく → 1 に戻りながら弾む
		}

		//この文字の番が来た瞬間だけ蹴る(前のフレームは手前、今のフレームで超えた)
		float when = (i + 1) * m_Param.kickDelay;
		if (m_IntroDone && prev < when && m_KickTime >= when)
		{
			m_LetterY[i].velocity -= m_Param.kickPower;		// 画面は下が + なので、上に蹴るのはマイナス
			m_LetterScale[i].velocity += m_Param.kickScale;	// ちょっと膨らむ
		}

		//上下：重力で落ちて、ばねで引き戻される
		//重力の分だけ自然長を上にずらしておくと、止まる位置がちょうど 0 になる
		float rest = -m_LetterY[i].mass * m_Param.gravity / m_Param.k;
		m_LetterY[i].Update(rest, m_Param.k, m_Param.att, m_Param.gravity, dt);

		//大きさ：重力はいらないので 0
		m_LetterScale[i].Update(1.0f, m_Param.k * 1.5f, m_Param.att, 0.0f, dt);

		//大きさは「文字の下の線」を中心に変える
		float s = m_LetterScale[i].position;
		float x0 = LETTER_SLICE[i];
		float w0 = LETTER_SLICE[i + 1] - x0;
		float cx = m_Param.x + x0 + w0 * 0.5f;				// 文字の真ん中の x
		float w = w0 * s;
		float h = TITLE_H * s;
		float top = m_Param.y + TITLE_BASE - TITLE_BASE * s + m_LetterY[i].position;

		m_Letter[i]->SetRect(cx - w * 0.5f, top, w, h);
		m_Letter[i]->SetAlpha(1.0f);
		m_Letter[i]->SetParam(XMFLOAT4(m_Time, 0.0f, 0.0f, 0.0f));	// 縁を走る光
	}

	//1周したら次の周へ(0 にしないで引き算。はみ出た分を次の周に残す)
	//デバッグ画面で間隔を短くしたときに何周分も超えていてもいいように while
	while (m_KickTime >= m_Param.kickInterval)
	{
		m_KickTime -= m_Param.kickInterval;
	}
}

//==============================================================================
//出てる文字をもう一回上から落とす(デバッグ画面のボタン用)
//==============================================================================
void TitleScene::DropLetters()
{
	for (int i = 0; i < TITLE_LETTERS; i++)
	{
		if (!m_LetterDropped[i])
		{
			continue;		// まだ出てきてない文字は Timeline に任せる
		}
		m_LetterY[i].position = m_Param.drop;
		m_LetterY[i].velocity = 0.0f;
		m_LetterScale[i].position = 1.3f;
		m_LetterScale[i].velocity = 0.0f;
	}
}

//==============================================================================
//F1 のデバッグ画面に「タイトル」の欄を出す(Manager::DrawDebugWindow から呼ばれる)
//==============================================================================
void TitleScene::DebugDraw()
{
	if (ImGui::CollapsingHeader("タイトル", ImGuiTreeNodeFlags_DefaultOpen))
	{
		TitleParam& p = m_Param;

		ImGui::DragFloat("X##title", &p.x, 1.0f, 0.0f, 1920.0f, "%.0f");
		ImGui::DragFloat("Y##title", &p.y, 1.0f, 0.0f, 1080.0f, "%.0f");

		ImGui::Separator();
		ImGui::Text("ばね");
		ImGui::SliderFloat("ばね係数", &p.k, 10.0f, 1000.0f, "%.0f");
		ImGui::SliderFloat("減衰係数", &p.att, 0.0f, 40.0f, "%.1f");
		ImGui::SliderFloat("重力", &p.gravity, 0.0f, 3000.0f, "%.0f");
		ImGui::SliderFloat("落とす高さ", &p.drop, -1200.0f, 0.0f, "%.0f");

		ImGui::Separator();
		ImGui::Text("定期的に跳ねる");
		ImGui::SliderFloat("間隔(秒)", &p.kickInterval, 0.2f, 5.0f, "%.2f");
		ImGui::SliderFloat("1文字のずれ(秒)", &p.kickDelay, 0.01f, 0.2f, "%.3f");
		ImGui::SliderFloat("蹴る速さ", &p.kickPower, 0.0f, 1500.0f, "%.0f");
		ImGui::SliderFloat("膨らみ", &p.kickScale, 0.0f, 3.0f, "%.2f");

		if (ImGui::Button("もう一回落とす"))
		{
			DropLetters();
		}
		ImGui::SameLine();
		if (ImGui::Button("初期値に戻す##title"))
		{
			p = TitleParam();
		}

		// 今の値を TitleParam の初期値の形でコピー。TitleScene.h に貼れば固定できる
		ImGui::SameLine();
		if (ImGui::Button("コードとしてコピー##title"))
		{
			char buf[512];
			snprintf(buf, sizeof(buf),
				"\tfloat x = %.1ff;\n\tfloat y = %.1ff;\n\tfloat drop = %.1ff;\n"
				"\tfloat k = %.1ff;\n\tfloat att = %.2ff;\n\tfloat gravity = %.1ff;\n"
				"\tfloat kickInterval = %.2ff;\n\tfloat kickDelay = %.3ff;\n"
				"\tfloat kickPower = %.1ff;\n\tfloat kickScale = %.2ff;\n",
				p.x, p.y, p.drop, p.k, p.att, p.gravity,
				p.kickInterval, p.kickDelay, p.kickPower, p.kickScale);
			ImGui::SetClipboardText(buf);
		}
	}
}
