#pragma once
#include "Scene.h"
#include <KamataEngine.h>

using namespace KamataEngine;

class TutorialScene : public Scene {
public:
	void Initialize() override;
	void Finalize() override;
	void Update() override;
	void Draw() override;

private:
	
	Sprite* tutorialImage_ = nullptr;
};