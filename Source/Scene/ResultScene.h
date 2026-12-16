#pragma once
#include "Scene.h"

class ResultScene : public Scene
{
protected:
	enum MENU
	{
		MENU_RETRY,
		MENU_SELECT,

		MENU_MAX
	};

private:
	float m_Time = 0.0f;   // シーンが始まってからの時間（演出用）

	class Polygon2D* m_MenuText[MENU_MAX];
	class Polygon2D* m_MenuSub[MENU_MAX];
	class Polygon2D* m_Cursor;
	class Polygon2D* m_CursorLine;
	int m_Select;

	class Polygon2D* m_Fade;
	float m_FadeTime;
	bool m_IsLeaving;

	class Audio* m_BGM;
	class Audio* m_SelectSE;
	class Audio* m_DecideSE;
				
public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

	void UpdateMenuLook();					// 選択に合わせて色と帯の位置を変える
	void Decide();							// 選んでいる項目で決定する
	int  HitMenu(int x, int y);
};
