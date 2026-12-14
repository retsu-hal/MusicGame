#include "Manager.h"
#include "Camera.h"

#define POS_MAX 100.0f
#define POS_MIN -100.0f
#define FOV_MAX 46.0f
#define FOV_MIN 44.0f

void CAMERA::Init()
{
	m_Layer = 0;
}

void CAMERA::Uninit()
{

}

void CAMERA::Update()
{

}

void CAMERA::Draw()
{
	// ビュー行列：どこから、どこを見るか
	XMFLOAT3 up = XMFLOAT3(0.0f, 1.0f, 0.0f);
	m_ViewMatrix = XMMatrixLookAtLH(
		XMLoadFloat3((XMFLOAT3*)&m_Position), XMLoadFloat3((XMFLOAT3*)&m_Target), XMLoadFloat3(&up));

	// 射影行列：近い面の上下左右を、画面のピクセルから決める
	//   近い面の大きさ = 画面のピクセル × (near ÷ 焦点距離)
	float k = m_Near / m_FocalLength;
	float left = -m_LensCenter.x * k;                     // 真正面より左に見える分
	float right = (SCREEN_WIDTH - m_LensCenter.x) * k;     // 右に見える分
	float top = m_LensCenter.y * k;                      // 上に見える分
	float bottom = -(SCREEN_HEIGHT - m_LensCenter.y) * k;   // 下に見える分
	m_ProjectionMatrix = XMMatrixPerspectiveOffCenterLH(left, right, bottom, top, m_Near, m_Far);

	Renderer::SetWorldMatrix(XMMatrixIdentity());
	Renderer::SetViewMatrix(m_ViewMatrix);
	Renderer::SetProjectionMatrix(m_ProjectionMatrix);
	Renderer::SetCameraPosition(m_Position);
}

//==============================================================================
//F1 のデバッグ画面に「カメラ」の欄を出す(Manager::DrawDebugWindow から呼ばれる)
//==============================================================================
void CAMERA::DebugDraw()
{
	if (ImGui::CollapsingHeader("カメラ", ImGuiTreeNodeFlags_DefaultOpen))
	{
		Vector3 pos = GetPosition();
		Vector3 dir = GetTarget() - pos;     // 位置 → 注視点
		float dist = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
		if (dist < 0.001f) dist = 0.001f;            // 0 で割らない

		// 向きから角度を出す（+ピッチ = 上向き、+ヨー = 右向き）
		float pitch = XMConvertToDegrees(asinf(dir.y / dist));
		float yaw = XMConvertToDegrees(atan2f(dir.x, dir.z));

		// 位置：動かしても向きは変えない（注視点も一緒に動かす）
		if (ImGui::DragFloat3("位置", &pos.x, 1.0f))
		{
			SetPosition(pos);
			SetTarget(pos + dir);
		}

		// 角度：距離はそのまま、向きだけ変えて注視点を置き直す
		bool angleChanged = false;
		angleChanged |= ImGui::SliderFloat("ピッチ(上下)", &pitch, -89.0f, 89.0f, "%.1f°");
		angleChanged |= ImGui::SliderFloat("ヨー(左右)", &yaw, -180.0f, 180.0f, "%.1f°");
		if (angleChanged)
		{
			float p = XMConvertToRadians(pitch);
			float y = XMConvertToRadians(yaw);
			Vector3 newDir(cosf(p) * sinf(y), sinf(p), cosf(p) * cosf(y));
			SetTarget(pos + newDir * dist);
		}

		Vector3 target = GetTarget();
		ImGui::Text("注視点  %.1f, %.1f, %.1f", target.x, target.y, target.z);
		ImGui::Text("注視点までの距離  %.1f", dist);
	}
}
