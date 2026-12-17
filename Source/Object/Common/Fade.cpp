//==============================================================================
//インクルード
//==============================================================================
#include "main.h"
#include "Manager.h"
#include "Fade.h"
#include "Polygon2D.h"
#include <algorithm>

//==============================================================================
//static メンバーの実体
//==============================================================================
Polygon2D* Fade::m_Board = nullptr;
Fade::STATE Fade::m_State = Fade::STATE_NONE;
float       Fade::m_Time = 0.0f;
float       Fade::m_ShaderTime = 0.0f;

//==============================================================================
//初期化処理
//==============================================================================
void Fade::Init()
{
	//AddGameObject は使わない(リストに入ると ChangeScene で消されるので、自分で new する)
	m_Board = new Polygon2D();
	m_Board->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_Board->SetPixelShader("shader\\HexCoverPS.cso");
	m_State = STATE_NONE;
}

//==============================================================================
//終了処理
//==============================================================================
void Fade::Uninit()
{
	m_Board->Uninit();
	delete m_Board;
	m_Board = nullptr;
}

//==============================================================================
//覆い始める
//==============================================================================
void Fade::Start()
{
	m_State = STATE_COVER;
	m_Time = 0.0f;
}

//==============================================================================
//更新処理
//==============================================================================
void Fade::Update()
{
	if (m_State == STATE_NONE)
	{
		return;
	}

	float dt = Manager::GetDeltaTime();
	if (m_State == STATE_OPEN)
	{
		dt = std::min(dt, 1.0f / 30.0f);	// 切替直後の重いフレームで、一気に開かないように
	}
	m_Time += dt;
	m_ShaderTime += dt;

	float cover = 0.0f;		// 覆う進み具合 0→1
	float open = 0.0f;		// 開く進み具合 0→1
	if (m_State == STATE_COVER)
	{
		cover = std::min(m_Time / COVER_TIME, 1.0f);
		if (m_Time >= COVER_TIME + HOLD_TIME)
		{
			m_State = STATE_OPEN;	// シーンはもう切り替わっているので、開き始める
			m_Time = 0.0f;
		}
	}
	else
	{
		cover = 1.0f;
		open = std::min(m_Time / OPEN_TIME, 1.0f);
		if (m_Time >= OPEN_TIME)
		{
			m_State = STATE_NONE;	// 開ききった。おしまい
		}
	}

	m_Board->SetParam(XMFLOAT4(m_ShaderTime, cover, open, 0.0f));
}

//==============================================================================
//描画処理
//==============================================================================
void Fade::Draw()
{
	if (m_State == STATE_NONE)
	{
		return;
	}
	m_Board->Draw();
}