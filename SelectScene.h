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
	uint32_t sampleTexture_ = TextureManager::Load("sample.png");

	// 矢印
	Sprite* left_;
	uint32_t leftTexture_ = TextureManager::Load("left.png");

	Sprite* right_;
	uint32_t rightTexture_ = TextureManager::Load("right.png");

	// 一旦4ステージでの実装
	Sprite* stageNo_[4];
	uint32_t stageNoTexture_[4];

	float StageNoX[4] = {600.0f, 800.0f, 1000.0f, 1200.0f};
	bool isStageNo[4] = {false, false, false, false};
	bool isLeftStop = true;
	bool isRightStop = false;
};