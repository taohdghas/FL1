#pragma once
#include "Fader.h"
#include "Scene.h"
#include <KamataEngine.h>

using namespace KamataEngine;

class TitleScene : public Scene {
public:
	void Initialize() override;
	void Finalize() override;
	void Update() override;
	void Draw() override;

private:
	Sprite* titlespace_ = nullptr;
	Sprite* titleLogo_ = nullptr;
	Sprite* startHint_ = nullptr;

	Fader fader;
	std::chrono::high_resolution_clock::time_point prevTime_;
	float getDeltaTime();

	bool isPush = false;
	bool isTuto = false;
	bool isSelect = false;
};