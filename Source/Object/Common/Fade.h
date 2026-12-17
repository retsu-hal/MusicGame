#pragma once

class Polygon2D;

//==============================================================================
// シーンをまたぐフェード(六角形が覆って、開く)
//  GameObject のリストに入れないので、ChangeScene で消されない
//==============================================================================
class Fade
{
public:
	static constexpr float COVER_TIME = 1.0f;	// 覆うのにかける時間(秒)。ChangeScene にもこれを渡す
	static constexpr float HOLD_TIME = 0.1f;	// 覆いきったまま待つ時間(この間にシーンが切り替わる)
	static constexpr float OPEN_TIME = 0.6f;	// 開くのにかける時間(秒)

private:
	enum STATE
	{
		STATE_NONE,		// 何もしていない(描かない)
		STATE_COVER,	// 覆っている途中(と、覆いきって待っている間)
		STATE_OPEN,		// 開いている途中
	};

	static Polygon2D* m_Board;		// 画面全体の板(HexCoverPS で描く)
	static STATE      m_State;
	static float      m_Time;		// 今の段階が始まってからの時間
	static float      m_ShaderTime;	// シェーダーに渡す時間(タイルの明暗を流す用)

public:
	static void Init();
	static void Uninit();
	static void Update();
	static void Draw();

	static void Start();		// 覆い始める。このあと ChangeScene(COVER_TIME) を呼ぶ
	static bool IsActive() { return m_State != STATE_NONE; }
};