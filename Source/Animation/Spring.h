#pragma once

// ばねの状態を表す構造体
struct Spring
{
	float position=0.0f;	//今の座標
	float velocity=0.0f;	//速度
	float mass = 1.0f;		//質量

	void Update(float rest, float k, float att, float gravity, float dt)
	{
		float tension = -k * (position - rest);				// ① 張力
		float resistance = -att * velocity;						// ② 抵抗力
		float weight = mass * gravity;					// ③ 重力
		float resultant = tension + resistance + weight;	// ④ 合力 = 張力 + 抵抗力 + 重力

		float acc = resultant / mass;						// ⑤ 合力と質量から加速度
		velocity += acc * dt;									// ⑥ 速度に加速度を加える
		position += velocity * dt;							// ⑦ 速度で位置を動かす
	}
};

