#include "TitleScene.h"
#include "SceneManager.h"

void TitleScene::Initialize() {
	


	
	titleLogo_ = Sprite::Create(TextureManager::Load("title.png"), {640.0f, 250.0f}, {1, 1, 1, 1}, {0.5f, 0.5f});
	titlespace_ = Sprite::Create(TextureManager::Load("space.png"), {640.0f, 450.0f}, {1, 1, 1, 1}, {0.5f, 0.5f});

	
}

void TitleScene::Finalize() {


	delete titleLogo_;
	titleLogo_ = nullptr;

	delete titlespace_;
	titlespace_ = nullptr;

	delete startHint_;
	startHint_ = nullptr;
}

void TitleScene::Update() {
	
	if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
		if (sceneManager_) {
			sceneManager_->ChangeScene(SceneType::Tutorial);
		}
	}
}

void TitleScene::Draw() {
	Sprite::PreDraw();

	if (titleLogo_)
		titleLogo_->Draw();
	if (titlespace_)
		titlespace_->Draw();
	if (startHint_)
		startHint_->Draw();

	Sprite::PostDraw();
}