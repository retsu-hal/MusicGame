#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "Input.h"
#include "Lane.h"
#include "Chart.h"
#include "Camera.h"
#include "Conductor.h"
#include "NoteManager.h"
#include "ShaderManager.h"
#include "TextureManager.h"
#include "Easing.h"
#include <algorithm>

// キーの文字の画像と幅
static const WCHAR* KEY_FILE[LANE_COUNT] = {
	L"asset\\texture\\02_Play\\text\\lane_key\\key_a.png",
	L"asset\\texture\\02_Play\\text\\lane_key\\key_s.png",
	L"asset\\texture\\02_Play\\text\\lane_key\\key_d.png",
	L"asset\\texture\\02_Play\\text\\lane_key\\key_f.png",
	L"asset\\texture\\02_Play\\text\\lane_key\\key_space.png" };
static const float KEY_W[LANE_COUNT] = { 26.0f, 26.0f, 27.0f, 26.0f, 81.0f };
static constexpr float KEY_Z = -50.0f; // キー枠の真ん中の奥行き

// ===============================================================
// Lane(床)
// ===============================================================
void Lane::Init()
{
	m_Layer = 1; // ノーツより奥

	// 頂点:原点が真ん中の 1×1 の板。
	VERTEX_3D vertex[4];
	{
		vertex[0].Position = XMFLOAT3(-0.5f, 0.5f, 0.0f); // 左上
		vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
		vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
		vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

		vertex[1].Position = XMFLOAT3(0.5f, 0.5f, 0.0f); // 右上
		vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
		vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
		vertex[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

		vertex[2].Position = XMFLOAT3(-0.5f, -0.5f, 0.0f); // 左下
		vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
		vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
		vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

		vertex[3].Position = XMFLOAT3(0.5f, -0.5f, 0.0f); // 右下
		vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
		vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
		vertex[3].TexCoord = XMFLOAT2(1.0f, 1.0f);
	}

	// 頂点バッファ生成
	D3D11_BUFFER_DESC bd{};
	bd.Usage = D3D11_USAGE_DEFAULT;
	bd.ByteWidth = sizeof(VERTEX_3D) * 4;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = 0;

	D3D11_SUBRESOURCE_DATA sd{};
	sd.pSysMem = vertex;

	Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_vertexBuffer);

	// シェーダー読み込み
	m_Shader = ShaderManager::Load("shader\\unlitTextureVS.cso", "shader\\unlitTexturePS.cso");
	m_NeonShader = ShaderManager::Load("shader\\unlitTextureVS.cso", "shader\\LaneLinePS.cso");
	m_FloorShader = ShaderManager::Load("shader\\unlitTextureVS.cso", "shader\\LaneFloorPS.cso");

	// テクスチャ読み込み
	m_WhiteTex = TextureManager::Load(L"asset\\texture\\00_Common\\icon\\white_square.png");
	m_LaneTex = TextureManager::Load(L"asset\\texture\\02_Play\\lane.png");

	for (int i = 0; i < LANE_COUNT; i++)
	{
		m_KeyTex[i] = TextureManager::Load(KEY_FILE[i]);
	}

}

void Lane::Uninit()
{
	m_vertexBuffer->Release();

	GameObject::Uninit();
}

void Lane::Update()
{
	float dt = Manager::GetDeltaTime();
	
	if (Conductor::IsPlaying())
	{
		int wheel = Input::GetMouseWheel();

		if (wheel > 0)		m_PlayerLayer = 1;
		else if (wheel < 0)		m_PlayerLayer = 0;
	}


	// 押したキーのレーンを光らせる（徐々に暗くする）
	for (int i = 0; i < LANE_COUNT; i++)
	{
		if (Input::GetKeyPress(Lane::KEYS[i]))
			m_Glow[i] = 1.0f;
		else
			m_Glow[i] = std::max(0.0f, m_Glow[i] - dt * 6.0f);
	}
}

void Lane::Draw()
{
	// プレイ画面の外(NoteManager がいない)では描かない
	NoteManager *noteManager = Manager::GetGameObject<NoteManager>();
	if (!noteManager)
		return;

	// ----- 共通の設定(最初に 1 回) -----
	Renderer::ClearDepth(); // 背景(2D)が書いた深度を消す(前のまま)

	// カメラ(3D のビュー・射影)
	if (CAMERA *camera = Manager::GetGameObject<CAMERA>())
		camera->Draw();

	// 入力レイアウト・シェーダー設定
	m_Shader->Set();

	// 頂点バッファ設定
	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_vertexBuffer, &stride, &offset);

	// プリミティブトポロジ設定
	Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	Renderer::SetDepthEnable(false); // 奥から順に描くので、深度は使わない

	XMMATRIX WorldMatrix, ScaleMatrix, RotMatrix, TransMatrix;
	MATERIAL material{};

	for(int layer=0;layer<2;layer++)
	{
		Layout lane;
		lane.height=LayerHeight(m_LaneLayer[layer]);

		bool active = (m_PlayerLayer == layer); // プレイヤーが操作している段かどうか

		float alpha = 0.35f;
		if (active) alpha = 1.0f;

		RotMatrix = XMMatrixRotationRollPitchYaw(XM_PIDIV2, 0.0f, 0.0f);


		// ----- 1. 床 + 押しているレーンの光(LaneFloorPS。板 1 枚) -----
		if(active)
		{ 
			m_FloorShader->Set();
			Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_LaneTex);



			ScaleMatrix = XMMatrixScaling(LANE_COUNT * Layout::laneWidth, Z_FAR - Z_NEAR, 1.0f); // 5レーンぶんの幅
			TransMatrix = XMMatrixTranslation(0.0f, lane.height, (Z_FAR + Z_NEAR) * 0.5f);   // 真ん中に1枚
			WorldMatrix = ScaleMatrix * RotMatrix * TransMatrix;
			Renderer::SetWorldMatrix(WorldMatrix);

			// Material設定
			material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 0.95f * alpha);	// 床(いない段は薄く)
			material.Emission = XMFLOAT4(0.59f, 0.47f, 1.0f, 0.45f);		// 光の色と一番濃いとき
			// キーの光は、いる段だけ
			material.Ambient = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
			material.Specular = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
			if (active)
			{
				material.Ambient = XMFLOAT4(m_Glow[0], m_Glow[1], m_Glow[2], m_Glow[3]); // レーン 0〜3 の光
				material.Specular = XMFLOAT4(m_Glow[4], 0.0f, 0.0f, 0.0f);                // レーン 4 の光
			}
			material.TextureEnable = true;
			Renderer::SetMaterial(material);

			Renderer::GetDeviceContext()->Draw(4, 0);
		}


		m_Shader->Set(); // 元のシェーダーに戻す
		Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_WhiteTex); // キー枠は白い画像を使う

		// ----- 2.両端のネオン(laneNeonPS。加算) -----
		m_NeonShader->Set();
		Renderer::SetAddEnable(true);


		ScaleMatrix = XMMatrixScaling(LANE_COUNT * lane.laneWidth, Z_FAR - Z_NEAR, 1.0f);
		TransMatrix = XMMatrixTranslation(0.0f, lane.height, (Z_FAR + Z_NEAR) * 0.5f);
		WorldMatrix = ScaleMatrix * RotMatrix * TransMatrix;
		Renderer::SetWorldMatrix(WorldMatrix);

		// Material設定
		material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
		material.Ambient = XMFLOAT4(m_Neon.left.x, m_Neon.left.y, m_Neon.left.z, 0.0f);     // 左の色
		material.Specular = XMFLOAT4(m_Neon.right.x, m_Neon.right.y, m_Neon.right.z, 0.0f);  // 右の色
		material.Emission = XMFLOAT4(m_Neon.falloff, m_Neon.intensity * alpha, m_Neon.core, LANE_COUNT * Layout::laneWidth);   // 太さ・強さ(いない段は暗く)・芯
		Renderer::SetMaterial(material);

		Renderer::GetDeviceContext()->Draw(4, 0);

		Renderer::SetAddEnable(false);
		m_Shader->Set(); // 元のシェーダーに戻す

		if (!active) continue; // プレイヤーが操作していない段は、キー枠と文字は描かない	

		// ----- 3. キーの枠-----
		for (int i = 0; i < LANE_COUNT; i++)
		{
			ScaleMatrix = XMMatrixScaling(0.76f * lane.laneWidth, 60.0f, 1.0f);
			TransMatrix = XMMatrixTranslation((i + 0.5f - LANE_COUNT * 0.5f) * lane.laneWidth, lane.height, KEY_Z);
			WorldMatrix = ScaleMatrix * RotMatrix * TransMatrix;
			Renderer::SetWorldMatrix(WorldMatrix);

			material.Diffuse = XMFLOAT4(0.59f, 0.47f, 1.0f, 0.10f + 0.35f * m_Glow[i]);
			Renderer::SetMaterial(material);

			Renderer::GetDeviceContext()->Draw(4, 0);
		}

		// ----- 4. キーの文字 -----
		for (int i = 0; i < LANE_COUNT; i++)
		{
			// 映ったときに、画像のピクセルどおりの大きさになるように k で割る
			ScaleMatrix = XMMatrixScaling(KEY_W[i] * (CAMERA_DIST + KEY_Z) / CAMERA_DIST, 41.0f * (CAMERA_DIST + KEY_Z) / CAMERA_DIST, 1.0f);
			TransMatrix = XMMatrixTranslation((i + 0.5f - LANE_COUNT * 0.5f) * lane.laneWidth, lane.height, KEY_Z);
			WorldMatrix = ScaleMatrix * RotMatrix * TransMatrix;
			Renderer::SetWorldMatrix(WorldMatrix);

			if (Input::GetKeyPress(Lane::KEYS[i]))
			{
				material.Diffuse = XMFLOAT4(0.949f, 0.941f, 0.980f, 1.0f);
			}
			else
			{
				material.Diffuse = XMFLOAT4(0.541f, 0.525f, 0.659f, 1.0f);
			}

			Renderer::SetMaterial(material);

			Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_KeyTex[i]); // キーごとに画像が違う
			Renderer::GetDeviceContext()->Draw(4, 0);
		}


	}

	
		Renderer::SetDepthEnable(true); // 122行目で切った深度を戻す
}

//==============================================================================
//F1 のデバッグ画面に「レーン」「レーンのネオン」の欄を出す(Manager::DrawDebugWindow から呼ばれる)
//==============================================================================
void Lane::DebugDraw()
{
	if (ImGui::CollapsingHeader("レーン"))
	{
		ImGui::SliderFloat("レーン幅(px)", &Layout::laneWidth, 80.0f, 250.0f, "%.1f");
		if (ImGui::Button("150 に戻す"))
			Layout::laneWidth = 150.0f;

		// Lane.h の Layout にそのまま貼れる形でコピー
		ImGui::SameLine();
		if (ImGui::Button("コードとしてコピー##lane"))
		{
			char buf[128];
			snprintf(buf, sizeof(buf),
				"\tstatic inline float laneWidth = %.1ff; // レーン幅(全部の Layout で共通)\n",
				Layout::laneWidth);
			ImGui::SetClipboardText(buf);
		}
	}

	if (ImGui::CollapsingHeader("レーンのネオン"))
	{
		NeonParam& n = m_Neon;
		ImGui::ColorEdit3("左の色", &n.left.x);
		ImGui::ColorEdit3("右の色", &n.right.x);
		ImGui::SliderFloat("にじみの幅(px)", &n.falloff, 1.0f, 40.0f, "%.1f");
		ImGui::SliderFloat("光の強さ", &n.intensity, 0.0f, 2.0f, "%.2f");
		ImGui::SliderFloat("芯の太さ(px)", &n.core, 0.0f, 6.0f, "%.2f");
		if (ImGui::Button("初期値に戻す"))
			n = NeonParam();

		// 今の値を NeonParam の初期値の形でコピー。Lane.h に貼り付ければ固定できる
		ImGui::SameLine();
		if (ImGui::Button("コードとしてコピー"))
		{
			char buf[512];
			snprintf(buf, sizeof(buf),
				"\tXMFLOAT3 left = XMFLOAT3(%.2ff, %.2ff, %.2ff);\n"
				"\tXMFLOAT3 right = XMFLOAT3(%.2ff, %.2ff, %.2ff);\n"
				"\tfloat falloff = %.2ff;\n"
				"\tfloat intensity = %.2ff;\n"
				"\tfloat core = %.2ff;\n",
				n.left.x, n.left.y, n.left.z,
				n.right.x, n.right.y, n.right.z,
				n.falloff, n.intensity, n.core);
			ImGui::SetClipboardText(buf);
		}
	}
}

void Lane::ResetLayer()
{
	m_PlayerLayer = 0;
}
