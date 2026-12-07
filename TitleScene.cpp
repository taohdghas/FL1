#include "TitleScene.h"
#include "SceneManager.h"
#include "SceneType.h"

using namespace KamataEngine;

float TitleScene::getDeltaTime() {
	using clock = std::chrono::high_resolution_clock;

	auto now = clock::now();

	std::chrono::duration<float> dt = now - prevTime_;
	prevTime_ = now;

	return dt.count();
}

void TitleScene::Initialize() {
	prevTime_ = std::chrono::high_resolution_clock::now();

	titleLogo_ = Sprite::Create(TextureManager::Load("titlescene.png"), {640.0f, 200.0f}, {1, 1, 1, 1}, {0.5f, 0.5f});

	titlespace_ = Sprite::Create(TextureManager::Load("space.png"), {640.0f, 500.0f}, {1, 1, 1, 1}, {0.5f, 0.5f});

	// フェードイン開始
	fader.setAlpha(0.0f);
	fader.fadeIn(2.0f);

	isPush = false;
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
	float dt = getDeltaTime();
	fader.update(dt);

	// フェード中はキー入力を受け付けない
	if (!fader.isFinished()) {
		return;
	}

	// SPACEキーでチュートリアルへ
	if (!isPush && Input::GetInstance()->TriggerKey(DIK_SPACE)) {
		isPush = true;
		fader.fadeOut(2.0f);
	}

	// フェードアウト完了後にシーン遷移
	if (isPush && fader.isFinished() && fader.getAlpha() <= 0.0f) {
		sceneManager_->ChangeScene(SceneType::Tutorial);
	}
}

void TitleScene::Draw() {
	Sprite::PreDraw();

	float fade = fader.getAlpha();

	if (titleLogo_) {
		titleLogo_->SetColor({1, 1, 1, fade});
		titleLogo_->Draw();
	}

	if (titlespace_) {
		titlespace_->SetColor({1, 1, 1, fade});
		titlespace_->Draw();
	}

	if (startHint_) {
		startHint_->SetColor({1, 1, 1, fade});
		startHint_->Draw();
	}

	Sprite::PostDraw();
}