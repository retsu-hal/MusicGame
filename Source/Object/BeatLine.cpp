#include "main.h"
#include "Manager.h"
#include "Renderer.h"
#include "BeatLine.h"
#include "Lane.h"          // Z_FAR, LANE_COUNT, LayerHeight, Layout
#include "Chart.h"
#include "Camera.h"
#include "Conductor.h"
#include "Settings.h"
#include "NoteManager.h"
#include "ShaderManager.h"
#include "TextureManager.h"
#include <cmath>

void BeatLine::Init()
{
	m_Layer = 1; // Lane と同じ。Lane の後に足せば Lane の上に描かれる

	// 原点が真ん中の 1×1 の板(Lane と同じもの)
	VERTEX_3D vertex[4];
	vertex[0] = { XMFLOAT3(-0.5f,  0.5f, 0.0f), XMFLOAT3(0.0f, 0.0f, 0.0f), XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), XMFLOAT2(0.0f, 0.0f) }; // 左上
	vertex[1] = { XMFLOAT3( 0.5f,  0.5f, 0.0f), XMFLOAT3(0.0f, 0.0f, 0.0f), XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), XMFLOAT2(1.0f, 0.0f) }; // 右上
	vertex[2] = { XMFLOAT3(-0.5f, -0.5f, 0.0f), XMFLOAT3(0.0f, 0.0f, 0.0f), XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), XMFLOAT2(0.0f, 1.0f) }; // 左下
	vertex[3] = { XMFLOAT3( 0.5f, -0.5f, 0.0f), XMFLOAT3(0.0f, 0.0f, 0.0f), XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), XMFLOAT2(1.0f, 1.0f) }; // 右下

	D3D11_BUFFER_DESC bd{};
	bd.Usage = D3D11_USAGE_DEFAULT;
	bd.ByteWidth = sizeof(VERTEX_3D) * 4;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA sd{};
	sd.pSysMem = vertex;
	Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_vertexBuffer);

	m_Shader = ShaderManager::Load("shader\\unlitTextureVS.cso", "shader\\unlitTexturePS.cso");
	m_WhiteTex = TextureManager::Load(L"asset\\texture\\00_Common\\icon\\white_square.png");
}

void BeatLine::Uninit()
{
	m_vertexBuffer->Release();
	GameObject::Uninit();
}

void BeatLine::Draw()
{
	// 拍の時刻は譜面から出す。NoteManager がいなければ何も描かない
	NoteManager* noteManager = Manager::GetGameObject<NoteManager>();
	if (!noteManager)
		return;
	Lane* lane = Manager::GetGameObject<Lane>();
	if (!lane)
		return;

	const Chart& chart = noteManager->GetChart();
	const float now = (float)Conductor::GetSongTime();
	const float speed = Settings::noteSpeed;
	const float height = Lane::LayerHeight(lane->GetPlayerLayer()); // 今いる段の高さ
	const float width = LANE_COUNT * Layout::laneWidth;               // レーン全部の幅

	// ----- 描く準備 -----
	if (CAMERA* camera = Manager::GetGameObject<CAMERA>())
		camera->Draw();
	m_Shader->Set();

	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_vertexBuffer, &stride, &offset);
	Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_WhiteTex);
	Renderer::SetDepthEnable(false); // 床と同じく、深度は使わない

	const XMMATRIX RotMatrix = XMMatrixRotationRollPitchYaw(XM_PIDIV2, 0.0f, 0.0f); // 板を床に寝かせる
	MATERIAL material{};
	material.TextureEnable = true;

	// ----- 線を手前から順に -----
	int beat = (int)std::floor(chart.SecToBeat(now)); // 今いる拍
	for (int k = 0; k < 64; k++, beat++)                // 念のため本数に上限
	{
		float z = ((float)chart.BeatToSec(beat) - now) * speed; // 残り秒 × 速さ = 奥行き(ノーツと同じ式)
		if (z > Z_FAR) break;     // 床の奥より向こうはもう描かない
		if (z < 0.0f) continue;   // 判定ラインを過ぎた線は描かない

		bool bar = (beat % 4 == 0);    // 小節の頭
		float fade = 1.0f - z / Z_FAR; // 奥ほど薄く

		// 線の太さ(奥行き方向)と濃さ。小節の頭は太く、濃く
		float lineDepth = 35.0f;
		float lineAlpha = 0.12f;
		if (bar)
		{
			lineDepth = 50.0f;
			lineAlpha = 0.35f;
		}

		XMMATRIX ScaleMatrix = XMMatrixScaling(width, lineDepth, 1.0f);
		XMMATRIX TransMatrix = XMMatrixTranslation(0.0f, height, z);
		Renderer::SetWorldMatrix(ScaleMatrix * RotMatrix * TransMatrix);

		material.Diffuse = XMFLOAT4(0.67f, 0.59f, 1.0f, lineAlpha * fade); // (170, 150, 255)
		Renderer::SetMaterial(material);

		Renderer::GetDeviceContext()->Draw(4, 0);
	}

	Renderer::SetDepthEnable(true);
}
