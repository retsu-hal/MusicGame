#include "main.h"
#include "NoteManager.h"
#include "Score.h"
#include "Combo.h"
#include "Audio.h"
#include "Conductor.h"
#include "Input.h"
#include "Manager.h"
#include "Settings.h"
#include "GameSession.h"
#include "NoteBase.h"
#include "TapNote.h"
#include "LongNote.h"
#include "ArcNote.h"
#include "WheelNote.h"
#include "FlickNote.h"
#include "Lane.h"
#include "Effect.h"
#include <algorithm>
#include <cmath>	// std::floor

// 達成率の割合(OnJudge の switch で使う)
static constexpr double RATE_PERFECT = 1.0;
static constexpr double RATE_GREAT = 0.7;
static constexpr double RATE_GOOD = 0.3;

static constexpr double LEAD_IN = 2.0;	   // 曲が始まるまでの待ち時間(秒)
static constexpr double END_WAIT = 2.0;	   // 最後のノーツから終了までの時間(秒)
static constexpr double FLICK_TIME = 0.05; // 左右フリックで見る時間(50ms)

void NoteManager::Init()
{
	// GameScene が先に足しておいたものを探す
	m_Score = Manager::GetGameObject<Score>();
	m_Combo = Manager::GetGameObject<Combo>();
	m_Effect = Manager::GetGameObject<Effect>();
}

void NoteManager::Uninit()
{
	Conductor::Stop();	  // シーンを抜けるとき、曲の時計を止める
	GameObject::Uninit(); // 親の後片付け(m_Music などのコンポーネント)
}

void NoteManager::Update()
{
	if (!Conductor::IsPlaying())
		return; // ポーズ中・再開のカウント中は何もしない
	GameObject::Update();

	const double now = Conductor::GetSongTime();
	const float dt = Manager::GetDeltaTime();

	// マウスの横の移動量で、カーソルを動かす(レーンの幅の中で止める)。左右フリック用に記録もする
	const float move = Input::GetMouseMoveX() * Settings::mouseSensitivity; // レーン単位

	// 動いたフレームだけ記録(動く前の位置も一緒に)
	if (move != 0.0f)
		m_MouseLog.push_back({now, move, m_CursorX});

	// 50ms より古い記録を捨てる(前から順に古いので、前だけ見ればいい)
	while (!m_MouseLog.empty() && now - m_MouseLog.front().time > FLICK_TIME)
		m_MouseLog.pop_front();

	m_CursorX += move;
	m_CursorX = std::clamp(m_CursorX, 0.0f, (float)LANE_COUNT);

	// 終了時刻を過ぎたら終わり
	if (m_Music && !m_Finished && now > m_EndTime)
		Finish();
}

bool NoteManager::LoadChart(const std::string &path)
{
	if (!m_Chart.Load(path))
		return false;

	m_Music = AddComponent<Audio>();
	m_Music->Load(m_Chart.audioPath.c_str(), Audio::TYPE_MUSIC);

	// ノーツの種類を足す(種類が増えたら、ここに1行足す)
	m_Notes.push_back(Manager::AddGameObject<ArcNote>());
	m_Notes.push_back(Manager::AddGameObject<WheelNote>());
	m_Notes.push_back(Manager::AddGameObject<TapNote>());
	m_Notes.push_back(Manager::AddGameObject<LongNote>());
	m_Notes.push_back(Manager::AddGameObject<FlickNote>());

	// 各種類に、自分の分を拾ってもらう
	double lastTime = 0.0;
	for (NoteBase *notes : m_Notes)
	{
		notes->SetManager(this);
		notes->Load(m_Chart);
		lastTime = std::max(lastTime, notes->GetLastTime());
	}

	// 終了時刻:最後のノーツ + 少し。ノーツがなければ曲の長さ
	if (lastTime > 0.0)
		m_EndTime = lastTime + END_WAIT;
	else
		m_EndTime = m_Music->GetLength();
	return true;
}

void NoteManager::Play()
{
	if (!m_Music)
		return;
	Lane* lane = Manager::GetGameObject<Lane>();

	if (lane)
		lane->ResetLayer();

	for (int &c : m_Count)
		c = 0;
	m_Fast = 0;
	m_Slow = 0;
	m_OffsetSumMs = 0.0;
	m_OffsetCount = 0;
	for (int &t : m_Timing)
		t = 0;
	m_Finished = false;
	m_CursorX = LANE_COUNT * 0.5f;
	m_MouseLog.clear();

	// 各種類をやり直して、判定の回数を数える
	m_TotalJudges = 0;
	for (NoteBase *notes : m_Notes)
	{
		notes->Reset(-LEAD_IN);
		m_TotalJudges += notes->GetJudgeCount();
	}

	m_Score->Reset();
	m_Score->SetTotalJudges(m_TotalJudges);
	m_Combo->Reset();

	Conductor::SetOffset(Settings::offsetMs / 1000.0);
	Conductor::Start(m_Music, -LEAD_IN);
}

//==============================================================================
// デバッグ用：曲の sec 秒の位置へ飛ぶ（前にも後ろにも）
//==============================================================================
void NoteManager::SeekTo(double sec)
{
	if (!m_Music)
		return;

	// 0秒〜曲の終わりの少し前に収める（終わりを超えると PlayFrom が鳴らさないので）
	sec = std::clamp(sec, 0.0, m_Music->GetLength() - 0.5);

	// ノーツを並べ直す：sec より前は Skip、後ろは未判定に戻る
	for (NoteBase *notes : m_Notes)
		notes->Reset(sec);

	// 集計もやり直す（戻したときに同じノーツを2回数えないように）
	for (int &c : m_Count)
		c = 0;
	m_Fast = 0;
	m_Slow = 0;
	m_OffsetSumMs = 0.0;
	m_OffsetCount = 0;
	for (int &t : m_Timing)
		t = 0;
	m_Score->Reset();
	m_Score->SetTotalJudges(m_TotalJudges);
	m_Combo->Reset();

	m_Finished = false;
	m_MouseLog.clear(); // 飛ぶ前のマウスの記録でフリック判定しないように

	Conductor::Start(m_Music, sec); // 音と時計をまとめて sec に合わせる
}

double NoteManager::GetLength() const
{
	if (!m_Music)
		return 0.0;
	return m_Music->GetLength();
}

void NoteManager::OnJudge(Judge judge, int lane, double diff, int width)
{
	m_Count[(int)judge]++;

	// 判定ごとに、達成率とコンボへ知らせる
	switch (judge)
	{
	case Judge::Perfect:
		m_Score->AddScore(RATE_PERFECT);
		m_Combo->AddCombo();
		break;
	case Judge::Great:
		m_Score->AddScore(RATE_GREAT);
		m_Combo->AddCombo();
		break;
	case Judge::Good:
		m_Score->AddScore(RATE_GOOD);
		m_Combo->AddCombo();
		break;
	case Judge::Bad:
	case Judge::Miss:
		m_Combo->ResetCombo();
		break; // 達成率は 0 なので足さない
	default:
		break;
	}

	// ずれの記録
	// ・MISS とスキップは、ずれが無いので数えない
	// ・width が 0 で来るのはロングの中継点とアークの判定。叩いたタイミングが無い(diff は必ず 0)ので数えない
	bool hasTiming = false;
	if (judge == Judge::Perfect || judge == Judge::Great || judge == Judge::Good || judge == Judge::Bad)
	{
		if (width > 0)
		{
			hasTiming = true;
		}
	}

	if (hasTiming)
	{
		double ms = diff * 1000.0;		// 秒 → ミリ秒。- なら早い、+ なら遅い

		// 平均用
		m_OffsetSumMs += ms;
		m_OffsetCount++;

		// グラフの箱(-135〜-125ms が 0 番、-5〜+5ms が 13 番、+125〜+135ms が 26 番)
		int bin = (int)std::floor((ms - PlayResult::TIMING_LEFT_MS) / PlayResult::TIMING_BIN_MS);
		bin = std::clamp(bin, 0, PlayResult::TIMING_BINS - 1);
		m_Timing[bin]++;

		// FAST / SLOW(PERFECT は数えない。ちょうど 0 はどっちでもない)
		if (judge != Judge::Perfect)
		{
			if (diff < 0.0)
			{
				m_Fast++;
			}
			else if (diff > 0.0)
			{
				m_Slow++;
			}
		}
	}

	// 判定文字と輪
	if (m_Effect)
		m_Effect->Show(judge, lane, width, diff);
}

// 曲が終わったら、結果を GameSession に書いて「終わった」印を立てる
void NoteManager::Finish()
{
	PlayResult &r = GameSession::result;
	r.title = m_Chart.title;
	r.achievement = m_Score->GetAchievement();
	r.perfect = m_Count[(int)Judge::Perfect];
	r.great = m_Count[(int)Judge::Great];
	r.good = m_Count[(int)Judge::Good];
	r.bad = m_Count[(int)Judge::Bad];
	r.miss = m_Count[(int)Judge::Miss];
	r.maxCombo = m_Combo->GetMaxCombo();
	r.totalNotes = m_TotalJudges; // ノーツの数ではなく判定の回数
	r.fast = m_Fast;
	r.slow = m_Slow;
	r.avgOffsetMs = 0.0;
	if (m_OffsetCount > 0)
	{
		r.avgOffsetMs = m_OffsetSumMs / m_OffsetCount;	// 全部 MISS だと 0 で割るので、そのときは 0 のまま
	}
	for (int i = 0; i < PlayResult::TIMING_BINS; i++)
	{
		r.timing[i] = m_Timing[i];
	}

	m_Finished = true; // シーン切り替えは GameScene が行う
}

// 直近 50ms の移動量の合計(+ なら右、- なら左)
float NoteManager::GetFlickMove() const
{
	float sum = 0.0f;
	for (const MouseSample &s : m_MouseLog)
		sum += s.move;
	return sum;
}

// 振り始めの位置 = いちばん古い記録の、動く前の位置。記録がなければ今の位置
float NoteManager::GetFlickStartX() const
{
	if (m_MouseLog.empty())
		return m_CursorX;
	return m_MouseLog.front().startX;
}

//==============================================================================
//F1 のデバッグ画面に「楽曲」の欄を出す(Manager::DrawDebugWindow から呼ばれる)
//==============================================================================
void NoteManager::DebugDraw()
{
	if (ImGui::CollapsingHeader("楽曲", ImGuiTreeNodeFlags_DefaultOpen))
	{
		double now = Conductor::GetSongTime();
		double length = GetLength();
		ImGui::Text("再生位置  %.1f / %.1f 秒", now, length);

		// 一時停止 / 再生。デバッグ画面で止めたときだけ、ここから再生できる
		// (Esc のポーズメニューで止めているときは、メニュー側で再開する)
		static bool debugPaused = false;
		if (Conductor::IsPlaying())
		{
			debugPaused = false;						// ポーズメニューから再開された時のために戻す
			if (ImGui::Button("一時停止"))
			{
				Conductor::Pause();
				debugPaused = true;
			}
		}
		else if (debugPaused)
		{
			if (ImGui::Button("再生"))
			{
				Conductor::ReStart();
				debugPaused = false;
			}
		}

		// ポーズ中に飛ぶと、ポーズメニューが出たまま曲が鳴り出すので止めておく
		if (!Conductor::IsPlaying())
		{
			ImGui::TextDisabled("ポーズ中はスキップできない");
		}
		else
		{
			if (ImGui::Button("-10秒")) SeekTo(now - 10.0);
			ImGui::SameLine();
			if (ImGui::Button("+10秒")) SeekTo(now + 10.0);

			// スライダーで好きな位置へ。ドラッグ中に毎フレーム飛ぶと音がブツブツになるので、離した瞬間だけ飛ぶ
			static float seekPos = 0.0f;
			static bool  dragging = false;
			if (!dragging) seekPos = (float)now;	// 触ってない間は今の位置に追従
			ImGui::SliderFloat("位置へ移動", &seekPos, 0.0f, (float)length, "%.1f 秒");
			dragging = ImGui::IsItemActive();		// スライダーを触ってるか（次のフレーム用）
			if (ImGui::IsItemDeactivatedAfterEdit())
				SeekTo(seekPos);
			// リザルトへスキップ:今までの判定のまま結果を書いて、曲が終わった扱いにする
			// (シーンの切り替えは、いつもどおり GameScene が IsFinished() を見てやる)
			ImGui::Separator();
			if (!m_Finished)
			{
				if (ImGui::Button("リザルトへスキップ"))
				{
					Finish();
				}
			}
		}
	}
}
