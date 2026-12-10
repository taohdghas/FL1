#pragma once
#include "Fader.h"
#include "KamataEngine.h"
#include "Scene.h"

using namespace KamataEngine;

class SelectScene : public Scene {
public:
	void Initialize() override;
	void Finalize() override;
	void Update() override;
	void Draw() override;

private:
	bool isPush;
	bool isPushTitle;
	bool isPushGame;

	Fader fader;
	std::chrono::high_resolution_clock::time_point prevTime_;
	float getDeltaTime();

	Sprite* sample_;
	uint32_t sampleTexture_ = TextureManager::Load("pushspace.png");
};