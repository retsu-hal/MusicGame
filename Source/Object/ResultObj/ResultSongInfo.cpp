/*==============================================================================

[ResultSongInfo.cpp]
														Author :Watanabe Retsu
														Date   :2026/12/16
--------------------------------------------------------------------------------

==============================================================================*/

//==============================================================================
//インクルード
//==============================================================================
#include "main.h"
#include "Manager.h"
#include "ResultSongInfo.h"
#include "Polygon2D.h"
#include "SongList.h"
#include "GameSession.h"
//==============================================================================
//マクロ宣言
//==============================================================================
// 左上の曲の情報
#define JACKET_X     (72.0f)	// ジャケットの左端(RESULT と左をそろえる)
#define JACKET_Y     (108.0f)	// ジャケットの上端
#define JACKET_SIZE  (108.0f)	// ジャケットの一辺
#define FRAME_WIDTH  (2.0f)		// ジャケットの枠の太さ

#define SONG_X       (JACKET_X + JACKET_SIZE + 30.0f)	// 曲名の左端(ジャケットの右 + 30)
#define TITLE_Y      (108.0f)	// 曲名の上端(ジャケットの上とそろえる)
#define ARTIST_Y     (174.0f)	// アーティスト名と難易度の上端
#define DIFF_SCALE   (0.6f)		// 難易度の文字の倍率
#define DIFF_GAP     (24.0f)	// アーティスト名から難易度までの間
//==============================================================================
//プロトタイプ宣言
//==============================================================================

//==============================================================================
//グローバル変数
//==============================================================================
static const XMFLOAT4 COLOR_SELECTED = { 0.949f, 0.941f, 0.980f, 1.0f };	// #F2F0FA
static const XMFLOAT4 COLOR_NORMAL = { 0.541f, 0.525f, 0.659f, 1.0f };	// #8A86A8
static const XMFLOAT4 COLOR_DIFF = { 0.616f, 0.549f, 1.0f,   1.0f };	// #9D8CFF 難易度

//==============================================================================
//初期化処理
//==============================================================================
void ResultSongInfo::Init()
{
	//左上の曲の情報(遊んだ曲は GameSession::songIndex に入っている)
	int song = GameSession::songIndex;
	if (song >= 0 && song < (int)SongList::songs.size())
	{
		const SongInfo& info = SongList::songs[song];

		//ジャケットの枠(ジャケットより少し大きい板を先に置いて、上にジャケットを重ねる)
		Polygon2D* frame = Manager::AddGameObject<Polygon2D>();
		frame->Init(JACKET_X - FRAME_WIDTH, JACKET_Y - FRAME_WIDTH,
			JACKET_SIZE + FRAME_WIDTH * 2.0f, JACKET_SIZE + FRAME_WIDTH * 2.0f,
			L"asset\\texture\\00_Common\\icon\\white_square.png");
		frame->SetColor(XMFLOAT4(0.541f, 0.525f, 0.659f, 0.5f));	// #8A86A8 を半透明に

		//ジャケット
		Polygon2D* jacket = Manager::AddGameObject<Polygon2D>();
		jacket->Init(JACKET_X, JACKET_Y, JACKET_SIZE, JACKET_SIZE, info.jacket.c_str());

		//曲名
		Polygon2D* title = Manager::AddGameObject<Polygon2D>();
		title->Init(SONG_X, TITLE_Y, info.titleWidth, info.titleHeight, info.titleImage.c_str());
		title->SetColor(COLOR_SELECTED);

		//アーティスト名(チュートリアルみたいに画像が無い曲は出さない)
		if (!info.artistImage.empty())
		{
			Polygon2D* artist = Manager::AddGameObject<Polygon2D>();
			artist->Init(SONG_X, ARTIST_Y, info.artistWidth, info.artistHeight, info.artistImage.c_str());
			artist->SetColor(COLOR_NORMAL);
		}

		//難易度(アーティスト名のすぐ右。チュートリアルは難易度が無いので出さない)
		const WCHAR* diffFile[DIFFICULTY_MAX] = {
			L"asset\\texture\\02_Play\\text\\easy.png",
			L"asset\\texture\\02_Play\\text\\hard.png" };
		const float diffWidth[DIFFICULTY_MAX] = { 117.0f, 126.0f };
		const float diffHeight[DIFFICULTY_MAX] = { 60.0f, 62.0f };

		int d = GameSession::difficulty;
		if (!info.tutorial && d >= 0 && d < DIFFICULTY_MAX)
		{
			float w = diffWidth[d] * DIFF_SCALE;
			float h = diffHeight[d] * DIFF_SCALE;
			float x = SONG_X + info.artistWidth + DIFF_GAP;
			float y = ARTIST_Y + (info.artistHeight - h) * 0.5f;	// アーティスト名と高さの真ん中をそろえる

			Polygon2D* diff = Manager::AddGameObject<Polygon2D>();
			diff->Init(x, y, w, h, diffFile[d]);
			diff->SetColor(COLOR_DIFF);
		}
	}

}