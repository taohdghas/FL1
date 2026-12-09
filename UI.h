#pragma once
#include <KamataEngine.h>
using namespace KamataEngine;

class UI {
public:
	// ポーズメニューの項目
	enum class PauseMenuAction { None, ShowControls, ToSelect, ToTitle };
	// 初期化
	void Initialize();
	// 終了
	void Finalize();
	// 更新
	void Update();
	// 描画
	void Draw();
	//チュートリアル文を描画
	void DrawTutorial();
	// デバック
	void Debug();
	// スプライトがクリックされたか
	bool IsSpriteClicked(Sprite* sprite);
	// 選択結果リセット
	void ResetPauseMenuAction() { pauseMenuAction_ = PauseMenuAction::None; }
	// ポーズメニューが表示されているか
	bool IsPauseMenuActive() { return isPauseMenuActive_; }
	//チュートリアルのステージ番号を設定
	void SetTutorialStage(int stageNumber);
	// 選択された項目を取得
	PauseMenuAction GetPauseMenuAction() { return pauseMenuAction_; }

private:
	// ボタンの拡大率を更新
	void UpdateButtonScale(Sprite* sprite, const Vector2& baseSize);
	// マウスがスプライトの範囲内か判定
	bool IsMouseOverSprite(Sprite* sprite);
private:
	//チュートリアル
	static constexpr int kTutorialCount = 5;
	// チュートリアル表示時間（秒）
	static constexpr float kTutorialDisplayTime = 5.0f;
	uint32_t tutorialTextures_[kTutorialCount] = {};
	// スプライトテクスチャ
	uint32_t pausemenuTexture_;
	uint32_t controlsButtonTexture_;
	uint32_t selectButtonTexture_;
	uint32_t titleButtonTexture_;
	uint32_t controlGuideTexture_;
	// ポーズメニュースプライト
	Sprite* pauseMenu_;
	// 操作説明項目スプライト
	Sprite* controlsButton_;
	// セレクトスプライト
	Sprite* selectButton_;
	// タイトルスプライト
	Sprite* titleButton_;
	// 操作説明スプライト
	Sprite* controlGuide_;
	//チュートリアルスプライト
	Sprite* tutorialSprites_[kTutorialCount] = {};
	// 選択された項目

	uint32_t qListHintTexture_;
	Sprite* qListHint_;
	uint32_t qBackHintTexture_;
	Sprite* qBackHint_;
    Vector2 qHintPosition_ = {160.0f, 70.0f};
	Vector2 qHintSize_ = {180.0f, 60.0f};

	
	PauseMenuAction pauseMenuAction_ = PauseMenuAction::None;
	// 各ボタンの通常サイズ
	Vector2 controlsButtonBaseSize_;
	Vector2 selectButtonBaseSize_;
	Vector2 titleButtonBaseSize_;
	// 拡大率
	const float hoverScale_ = 1.1f;
	//表示中のチュートリアル番号
	int tutorialStage_ = 0;
	//チュートリアル文残り時間
	float tutorialTimer_ = 0.0f;
	// ポーズメニュー描画フラグ
	bool isPauseMenuActive_ = false;
	// 操作説明描画フラグ
	bool isControlGuideActive_ = false;
};