#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "Camera.h"
#include "GameObject.h"
#include "GameScene.h"
#include "TitleScene.h"
#include "Audio.h"
#include "ShaderManager.h"
#include "TextureManager.h"
#include "Conductor.h"
#include "Settings.h"
#include "NoteManager.h"
#include "Lane.h"
#include "Fade.h"
#include <cmath>

// staticメンバー変数はcppで定義する必要がある
std::list<GameObject *> Manager::m_GameObjects;
Scene *Manager::m_Scene = nullptr;
Scene *Manager::m_NextScene = nullptr;
float Manager::m_ChangeSceneTime = 5.0f;

float Manager::m_DeltaTime = 1.0f / 60.0f;

bool Manager::m_ShowDebug = false;
bool Manager::m_DebugChangedMouse = false;

void Manager::Init()
{
	Input::Init();
	Renderer::Init();
	Audio::InitMaster();
	Conductor::Init();
	Settings::Load(); // 前回の設定（ハイスピード・オフセット）
	Audio::ApplyVolume();
	Conductor::SetOffset(Settings::offsetMs / 1000.0);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();

	// 日本語フォント（Windows に最初から入っているメイリオ）
	ImGuiIO &io = ImGui::GetIO();
	ImFont *font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\meiryo.ttc", 18.0f);
	IM_ASSERT(font != nullptr); // 読み込めなかったら止める

	ImGui_ImplWin32_Init(GetWindow());
	ImGui_ImplDX11_Init(Renderer::GetDevice(), Renderer::GetDeviceContext());

	Fade::Init();
	ChangeScene<TitleScene>();
}

void Manager::Uninit()
{
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	for (GameObject *obj : m_GameObjects)
		obj->Uninit();
	for (GameObject *obj : m_GameObjects)
		delete obj;
	m_GameObjects.clear();

	if (m_Scene != nullptr)
	{
		m_Scene->Uninit();
		delete m_Scene;
	}

	ShaderManager::Unload();
	TextureManager::Unload();
	
	Fade::Uninit();
	Renderer::Uninit();
	Input::Uninit();
	Audio::UninitMaster();

}

void Manager::Update()
{
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	// ImGui もゲーム画面（SCREEN_WIDTH x SCREEN_HEIGHT）の座標で描く。ウィンドウの大きさは Renderer::End で合わせる
	ImGui::GetIO().DisplaySize = ImVec2((float)SCREEN_WIDTH, (float)SCREEN_HEIGHT);
	ImGui::NewFrame();

	float dt = GetDeltaTime();
	Input::Update();
	Conductor::Update();

#ifdef _DEBUG	// デバッグ画面は Debug ビルドだけ(Release の提出版では出さない)
	// F1：デバッグ画面の表示 ⇔ 非表示
	if (Input::GetKeyTrigger(VK_F1))
	{
		m_ShowDebug = !m_ShowDebug;

		if (m_ShowDebug)
		{
			// 相対モード（プレイ中）ならカーソルを出す
			m_DebugChangedMouse = (Input::GetMouseMode() == Input::MOUSE_MODE_RELATIVE);
			if (m_DebugChangedMouse)
				Input::SetMouseMode(Input::MOUSE_MODE_ABSOLUTE);
		}
		else if (m_DebugChangedMouse)
		{
			// 自分で変えたときだけ元に戻す
			Input::SetMouseMode(Input::MOUSE_MODE_RELATIVE);
			m_DebugChangedMouse = false;
		}
	}
	DrawDebugWindow();	// m_Scene->Update より前：変えた値がこのフレームの処理にすぐ効く
#endif // _DEBUG

	if (m_Scene != nullptr)
		m_Scene->Update();

	for (GameObject *gameObject : m_GameObjects)
		gameObject->Update();

	// ゲームオブジェクトの削除　【ラムダ式】
	m_GameObjects.remove_if([](GameObject *object)
							{ return object->Destroy(); });

	Fade::Update();

	// シーンの切り替え
	if (m_NextScene != nullptr)
	{
		m_ChangeSceneTime -= dt;

		if (m_ChangeSceneTime <= 0.0f)
		{
			// 現在のシーンを破棄
			if (m_Scene != nullptr)
			{
				m_Scene->Uninit();
				delete m_Scene;
			}

			// ゲームオブジェクトの削除
			for (GameObject *gameObject : m_GameObjects)
			{
				gameObject->Uninit();
				delete gameObject;
			}
			m_GameObjects.clear();

			Profiler::Clear();
			m_DebugChangedMouse = false;	// 新しいシーンが自分でモードを決めるので、戻す責任は捨てる
			m_Scene = m_NextScene;
			{
				ScopedSceneTimer sceneTimer; // シーン全体の実ロード時間(実経過)
				m_Scene->Init();
			}
			Profiler::Dump();
			m_NextScene = nullptr;
		}
	}
};

void Manager::Draw()
{
	Renderer::Begin();

	// Z値計算
	CAMERA *camera = GetGameObject<CAMERA>();

	if (camera)
	{
		Vector3 forward = camera->GetForward();
		Vector3 position = camera->GetPosition();

		// Z値計算
		for (GameObject *gameObject : m_GameObjects)
		{
			if (gameObject != nullptr)
			{
				gameObject->CalcCameraZ(position, forward);
			}
		}

		// Z値でソート
		m_GameObjects.sort([](GameObject *a, GameObject *b)
						   { return a->GetCameraZ() > b->GetCameraZ(); });
	}

	// レイヤー順で描画
	for (int layer = 0; layer < 4; layer++)
	{
		for (GameObject *gameObject : m_GameObjects)
		{
			if (gameObject != nullptr)
			{
				if (gameObject->GetLayer() == layer)
					gameObject->Draw();
			}
		}
	}

	Fade::Draw();	

	// デバッグ表示
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

	Renderer::End();
}

//==============================================================================
// F1 のデバッグ画面：設定の全項目・カメラ・楽曲のスキップ
//==============================================================================
void Manager::DrawDebugWindow()
{
	if (!m_ShowDebug) { return; }	// F1 で開いているときだけ

	ImGui::SetNextWindowPos(ImVec2(20.0f, 20.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(440.0f, 0.0f), ImGuiCond_FirstUseEver);
	ImGui::Begin("デバック画面");

	//---------------- 設定 ----------------
	if (ImGui::CollapsingHeader("設定", ImGuiTreeNodeFlags_DefaultOpen))
	{
		// ハイスピード：中身は 800 とかだけど、設定画面に合わせて 8.0 で見せる
		float hiSpeed = Settings::noteSpeed / 100.0f;
		if (ImGui::SliderFloat("ハイスピード", &hiSpeed, 2.0f, 20.0f, "%.1f"))
			Settings::noteSpeed = hiSpeed * 100.0f;

		// 判定オフセットは Conductor に渡さないと効かない
		if (ImGui::SliderFloat("判定オフセット(ms)", &Settings::offsetMs, -200.0f, 200.0f, "%.0f"))
			Conductor::SetOffset(Settings::offsetMs / 1000.0);

		ImGui::SliderFloat("表示オフセット(ms)", &Settings::visualOffsetMs, -200.0f, 200.0f, "%.0f");

		// マウス感度：中身 0.025 → 表示 2.50
		float sens = Settings::mouseSensitivity * 100.0f;
		if (ImGui::SliderFloat("マウス感度", &sens, 0.10f, 5.00f, "%.2f"))
			Settings::mouseSensitivity = sens / 100.0f;

		ImGui::Checkbox("レイヤーガイド", &Settings::layerGuide);
		ImGui::Checkbox("FAST / SLOW", &Settings::fastSlow);

		// フルスクリーンは値を書き換えるだけじゃ切り替わらないので関数を呼ぶ
		bool full = IsFullscreen();
		if (ImGui::Checkbox("フルスクリーン", &full))
			ToggleFullscreen();

		// 音量：どれか変わったら XAudio2 に反映
		bool volChanged = false;
		volChanged |= ImGui::SliderInt("全体の音量", &Settings::masterVolume, 0, 100);
		volChanged |= ImGui::SliderInt("曲の音量", &Settings::musicVolume, 0, 100);
		volChanged |= ImGui::SliderInt("SE の音量", &Settings::seVolume, 0, 100);
		if (volChanged)
			Audio::ApplyVolume();

		if (ImGui::Button("settings.json に保存"))
			Settings::Save();
	}

	//---------------- 各シーン・オブジェクトの欄 ----------------
	// 中身はそれぞれの DebugDraw に書いてある。書いてないクラスは親の空っぽの関数が呼ばれて何も出ない
	if (m_Scene != nullptr)
	{
		m_Scene->DebugDraw();
	}

	for (GameObject *gameObject : m_GameObjects)
	{
		gameObject->DebugDraw();
	}

	ImGui::End();
}
