#pragma once
#include "Scene.h"
#include "ExitDialog.h"
#include "Timeline.h"
#include "Spring.h"

// タイトル文字の調整値(F1 のデバッグ画面から変えられる)
struct TitleParam
{
	float x = 200.0f;				// タイトルの左上
	float y = 203.0f;
	float drop = -500.0f;			// どれだけ上から落とすか
	float k = 260.0f;				// ばね係数
	float att = 9.0f;				// 減衰係数(小さいほどよく弾む)
	float gravity = 980.0f;			// 重力加速度(px/秒²)
	float kickDelay = 0.04f;		// 1文字ずつのずれ(秒)
	float kickPower = 300.0f;		// 上に蹴る速さ(px/秒)
	float kickScale = 0.5f;			// 蹴ったときの膨らみ
	float kickInterval = 2.0f;		// 何秒ごとに跳ねるか
};

class TitleScene :public Scene
{
protected:
	// メニューの項目(上から順)
	enum MENU
	{
		MENU_START,
		MENU_SETTINGS,
		MENU_EXIT,

		MENU_MAX
	};


public:
	static const int TITLE_LETTERS = 9;				// Re:sonare を何枚に切るか
	class Polygon2D* m_Letter[TITLE_LETTERS];		// 1文字ずつの板
	Spring m_LetterY[TITLE_LETTERS];				// 上下のずれ(0 で元の位置)
	Spring m_LetterScale[TITLE_LETTERS];			// 大きさ(1 で元の大きさ)
	bool   m_LetterDropped[TITLE_LETTERS];			// もう落とし始めたか

	class Polygon2D* m_MenuText[MENU_MAX];
	class Polygon2D* m_Cursor;				// 選択中の帯
	class Polygon2D* m_CursorLine;			// 帯の左の水色の線
	int m_Select;							// 選択中の項目(MENU の値)

	static const int RingCount = 7;	// リングの数
	class TitleRing* m_Ring[RingCount];				// タイトルのリング

	class TitleMusicWave* m_Wave;					// タイトルの音に合わせた波の波形

	class TitleShard* m_Shard;					// タイトルの破片

	class TitleSpark* m_Spark;					// タイトルの破片の光

	class TitleRay* m_Ray;						// タイトルの光の筋

	class Polygon2D* m_Fade;				// フェード用の黒い板
	float m_FadeTime;						// フェードが始まってからの時間(秒)
	bool  m_IsLeaving;						// true: 次の画面へ出ていく途中(フェードアウト中)

	float m_Time=0.0f;							// タイトルを開いてからの時間(ロゴの光に使う)

	class Audio* m_SelectSE;				// 選択が変わったときの音
	class Audio* m_DecideSE;				// 決定したときの音
	class Audio* m_BGM;						// タイトルのBGM

	ExitDialog m_ExitDialog;				// 終了確認
	class Polygon2D* m_GuideEscExit;		// キーガイド「Esc 終了」
	class Polygon2D* m_GuideEscCancel;		// キーガイド「Esc キャンセル」

	class Polygon2D* m_Emblem;				// 左の丸いロゴ(今は Init の中の変数なので、メンバーにする)
	class Polygon2D* m_GuideLine;			// キーガイドの区切り線
	class Polygon2D* m_GuideDecide;			// キーガイド「Click 決定」

	Timeline m_TimeLine;						// 出てくる演出の段取り
	bool     m_IntroDone;					// 出てくる演出が終わったか

	void UpdateTimeline();						// 出てくる演出の見た目を Timeline の値に合わせる

	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
	void DebugDraw() override;				// F1 のデバッグ画面の「タイトル」欄

	void UpdateMenuLook();					// 選択に合わせて色と帯の位置を変える
	int  HitMenu(int x, int y);				// (x, y) にある項目の番号。どれにも当たらなければ -1

	void OpenExitDialog();					// 終了確認を開いて、キーガイドを切り替える
	void SetEscGuide(bool cancel);			// true:「Esc キャンセル」 false:「Esc 終了」

	void UpdateLetters(float dt);					// 文字のバネを動かして、位置と大きさに反映する

	float m_KickTime = 0.0f;						// 前に跳ねさせてからの時間(秒)
	TitleParam m_Param;								// タイトル文字の調整値
	TitleParam& GetParam() { return m_Param; }		// デバッグ画面から触る用
	void DropLetters();								// 出てる文字をもう一回上から落とす
};