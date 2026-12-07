#include "SelectScene.h"
#include "SceneManager.h"
#include "SceneType.h"

using namespace KamataEngine;

float SelectScene::getDeltaTime() {
	using clock = std::chrono::high_resolution_clock;

	auto now = clock::now();

	std::chrono::duration<float> dt = now - prevTime_;
	prevTime_ = now;

	return dt.count();
}

// 初期化
void SelectScene::Initialize() {
	prevTime_ = std::chrono::high_resolution_clock::now();

	sample_ = Sprite::Create(sampleTexture_, {0.0f, 0.0f}, {1, 1, 1, 1});
	left_ = Sprite::Create(leftTexture_, {450.0f, 600.0f}, {1, 1, 1, 1});
	right_ = Sprite::Create(rightTexture_, {750.0f, 600.0f}, {1, 1, 1, 1});

	stageNoTexture_[0] = TextureManager::Load("1.png");
	stageNoTexture_[1] = TextureManager::Load("2.png");
	stageNoTexture_[2] = TextureManager::Load("3.png");
	stageNoTexture_[3] = TextureManager::Load("4.png");

	for (int i = 0; i < 4; i++) {
		stageNo_[i] = Sprite::Create(stageNoTexture_[i], {StageNoX[i], 400.0f}, {1, 1, 1, 1});
	}

	fader.setAlpha(0.0f);
	fader.fadeIn(1.0f);

	isPush = false;
	isPushTitle = false;
	isPushGame = false;
}

// 終了
void SelectScene::Finalize() {}

// 更新
void SelectScene::Update() {
	float dt = getDeltaTime();
	fader.update(dt);

	// フェード中なら操作不可
	if (!fader.isFinished()) {
		return;
	}

	
	// 始めのステージ・ラストのステージから先に進まないように
	if (StageNoX[0] == 600.0f) {
		isLeftStop = true;
	} else {
		isLeftStop = false;
	}

	if (StageNoX[3] == 600.0f) {
		isRightStop = true;
	} else {
		isRightStop = false;
	}

	// ステージ変更
	if (!isPush && !isLeftStop && Input::GetInstance()->TriggerKey(DIK_A)) {
		for (int i = 0; i < 4; i++) {
			StageNoX[i] += 200.0f;
		}
	}

	if (!isPush && !isRightStop && Input::GetInstance()->TriggerKey(DIK_D)) {
		for (int i = 0; i < 4; i++) {
			StageNoX[i] -= 200.0f;
		}
	}

	// SPACEキーでゲーム画面へ
	if (!isPush && Input::GetInstance()->PushKey(DIK_SPACE)) {
		isPush = true;
		isPushGame = true;
		fader.fadeOut(1.0f);
	}

	if (isPushGame) {
		for (int i = 0; i < 4; i++) {
			if (StageNoX[i] == 600.0f) {
				isStageNo[i] = true;
			}
		}
	}

	// ENTERキーでタイトル画面へ
	if (!isPush && Input::GetInstance()->PushKey(DIK_RETURN)) {
		isPush = true;
		isPushTitle = true;
		fader.fadeOut(1.0f);
	}

	// フェードアウト完了後にシーン遷移
	if (fader.isFinished() && fader.getAlpha() <= 0.0f) {
		if (isPushTitle) {
			sceneManager_->ChangeScene(SceneType::Title);
		} else if (isPushGame) {

			if (isStageNo[0]) {
				sceneManager_->ChangeScene(SceneType::Game);
			}

			else if (isStageNo[1]) {
				sceneManager_->ChangeScene(SceneType::Game);
			}
			
			else if (isStageNo[2]) {
				sceneManager_->ChangeScene(SceneType::Game);
			}
			
			else if (isStageNo[3]) {
				sceneManager_->ChangeScene(SceneType::Game);
			}
		}
	}
}

// 描画
void SelectScene::Draw() {
	// DirectXCommonインスタンスの取得
	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	// スプライト描画前処理
	Sprite::PreDraw(dxCommon->GetCommandList());

	float fade = fader.getAlpha();

	sample_->SetColor({1, 1, 1, fade});
	sample_->Draw();

	left_->SetColor({1, 1, 1, fade});
	if (!isLeftStop) {
		left_->Draw();
	}

	right_->SetColor({1, 1, 1, fade});
	if (!isRightStop) {
		right_->Draw();
	}

	
	for (int i = 0; i < 4; i++) {
		stageNo_[i]->SetPosition({StageNoX[i], 400.0f});
		stageNo_[i]->SetColor({1, 1, 1, fade});
		stageNo_[i]->Draw();
	}

	// スプライト描画後処理
	Sprite::PostDraw();
}