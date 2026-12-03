#pragma once
#include "Scene.h"

class LoadingScene : public Scene
{
public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
};

