// TutorialScene.cpp
#include "TutorialScene.h"
#include "SceneManager.h"

void TutorialScene::Initialize() {
	

	
	tutorialImage_ = Sprite::Create(TextureManager::Load("tutorial.png"), {640.0f, 360.0f}, {1, 1, 1, 1}, {0.5f, 0.5f});
}

void TutorialScene::Finalize() {
	

	delete tutorialImage_;
	tutorialImage_ = nullptr;
}

void TutorialScene::Update() {
	
	if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
		if (sceneManager_) {
			sceneManager_->ChangeScene(SceneType::Select);
		}
	}
}

void TutorialScene::Draw() {
	Sprite::PreDraw();

	
	if (tutorialImage_)
		tutorialImage_->Draw();

	Sprite::PostDraw();
}