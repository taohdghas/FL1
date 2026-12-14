#include "GameScene.h"
#include "MyMath.h"
#include "SceneManager.h"
#include <cstring>
#include <imgui.h>

void GameScene::Initialize() {
	// カメラの初期化
	camera_.translation_ = {21.9f, 11.5f, -31.0f};
	camera_.Initialize();
	// ステージ管理初期化
	currentStageIndex_ = 0;
	isClearTriggered_ = false;
	csvPath_ = stagePaths_[0];
	// CSVパスを入力欄に設定
	strncpy_s(csvPathBuffer_, sizeof(csvPathBuffer_), csvPath_.c_str(), _TRUNCATE);
	// マップを読み込む
	if (mapChip_.Initialize(csvPath_, 2.0f)) {
		message_ = "Map loaded.";
	} else {
		message_ = "Failed to load map.";
	}
	// プレイヤーの初期位置を設定
	Vector3 spawnPosition;

	if (mapChip_.GetPlayerSpawnPosition(spawnPosition)) {
		// CSVにプレイヤー配置マス（3）がある場合
		player_.Initialize(spawnPosition);
	} else {
		// 配置マスがない場合の初期位置
		player_.Initialize({0.0f, 5.0f, 0.0f});
	}

	// ポーズメニュー
	ui_ = std::make_unique<UI>();
	ui_->Initialize();
	//チュートリアル文
	ui_->SetTutorialStage(currentStageIndex_ + 1);
	// リセットゲージスプライト
	resetMeterSprite_ = Sprite::Create(TextureManager::Load("resetmeter.png"), resetMeterPosition_);
	resetMeterSprite_->SetSize(resetMeterSize_);
	// 数字スプライト
	for (int digitPosition = 0; digitPosition < 3; ++digitPosition) {
		for (int number = 0; number < 10; ++number) {
			std::string texturePath = std::to_string(number) + ".png";
			resetPercentSprites_[digitPosition][number] = Sprite::Create(TextureManager::Load(texturePath), resetPercentPosition_);
			resetPercentSprites_[digitPosition][number]->SetSize(resetPercentDigitSize_);
		}
	}
	//%記号
	resetPercentSymbolSprite_ = Sprite::Create(TextureManager::Load("percent.png"), resetPercentPosition_);
	resetPercentSymbolSprite_->SetSize(resetPercentSymbolSize_);
	// エレメントシステム
	elementSystem_ = std::make_unique<ElementSystem>();
	// エレメントUI
	elementUI_ = std::make_unique<ElementUI>();
	elementUI_->Initialize();
	// 各エレメントを登録
	elementUI_->AddPanel(ElementType::Fire, "fire_element_panel.png", {200.0f, 660.0f}, {100.0f, 100.0f});
	elementUI_->AddPanel(ElementType::Water, "water_element_panel.png", {400.0f, 660.0f}, {100.0f, 100.0f});
	elementUI_->AddPanel(ElementType::Gas, "gas_element_panel.png", {600.0f, 660.0f}, {100.0f, 100.0f});
	elementUI_->AddPanel(ElementType::Electric, "elec_element_panel.png", {800.0f, 660.0f}, {100.0f, 100.0f});
	elementUI_->AddPanel(ElementType::Stone, "stone_element_panel.png", {1000.0f, 660.0f}, {100.0f, 100.0f});
}
// 終了
void GameScene::Finalize() {
	mapChip_.Finalize(); // マップチップ
	// 各共有モデルを解放
	Block::FinalizeModels();
	Fire::FinalizeModel();
	Switch::FinalizeModel();
	Door::FinalizeModel();
	ui_->Finalize();          // ポーズメニュー
	delete resetMeterSprite_; // リセットゲージスプライト
	// 数字スプライトの削除
	for (int digitPosition = 0; digitPosition < 3; ++digitPosition) {
		for (int number = 0; number < 10; ++number) {
			delete resetPercentSprites_[digitPosition][number];
			resetPercentSprites_[digitPosition][number] = nullptr;
		}
	}
	delete resetPercentSymbolSprite_; //%スプライト
	// エレメントUI
	if (elementUI_) {
		elementUI_->Finalize();
		elementUI_.reset();
	}
	// エレメントシステム
	if (elementSystem_) {
		elementSystem_->Clear();
		elementSystem_.reset();
	}
}
// 更新
void GameScene::Update() {
	// マップチップの更新
	mapChip_.Update();

	// 終点到達チェック（ポーズ中は無効）
	if (!ui_->IsPauseMenuActive()) {
		CheckGoal();
	}
	// マップエディタ
	DrawMapEditor();
	// UI更新
	ui_->Update();

	switch (ui_->GetPauseMenuAction()) {
	case UI::PauseMenuAction::ShowControls:
		message_ = "Show Controls selected.";
		break;
	case UI::PauseMenuAction::ToSelect:
		sceneManager_->ChangeScene(SceneType::Select);
		return;
	case UI::PauseMenuAction::ToTitle:
		sceneManager_->ChangeScene(SceneType::Title);
		return;
	case UI::PauseMenuAction::None:
		break;
	default:
		break;
	}

#ifdef _DEBUG
	// UIデバック
	ui_->Debug();
	// カメラ移動(デバック用)
	// UpdateCamera();
	// ImGui更新
	UpdateImGui();
#endif
	// ポーズメニューが表示されているならスキップ
	if (ui_->IsPauseMenuActive()) {
		return;
	}
	// プレイヤーの更新
	player_.Update();
	// プレイヤーとブロックの衝突解決（終点はスキップされる）
	mapChip_.ResolvePlayerCollision(player_);
	// リセット
	Reset();
	// カメラ行列を更新
	camera_.UpdateMatrix();
	camera_.TransferMatrix();
	// プレイヤーのスクリーン座標を取得
	playerScreenPosition_ = GetPlayerScreenPosition();
	// エレメントシステムの更新
	elementSystem_->Update(1.0f / 60.0f);
	// プレイヤーのスクリーン座標を取得
	playerScreenPosition_ = GetPlayerScreenPosition();
	// エレメントUIの更新
	ElementType connectedElement = elementUI_->Update(playerScreenPosition_);
	// 接続に成功したら切り替える
	if (connectedElement != ElementType::None) {
		elementSystem_->Connect(connectedElement, fireDuration_);
	}
	// 右クリックしたらエレメント解除
	if (elementUI_->IsClearRequested()) {
		elementSystem_->Clear();
	}
	// エレメントシステムの状態をプレイヤーに反映
	player_.SetElement(elementSystem_->GetCurrentElement());
	// Playerとスイッチの接触判定
	mapChip_.ResolveSwitchCollision(player_);
	// 火のギミックとの接触判定
	if (mapChip_.ResolveFireCollision(player_)) {
		// 火に触れたらステージリトライ
		LoadStage(currentStageIndex_);
		return;
	}
	// デバッグ表示
#ifdef _DEBUG
	elementUI_->Debug(*elementSystem_, playerScreenPosition_);
#endif
}
// 描画
void GameScene::Draw() {
	Model::PreDraw();

	mapChip_.Draw(camera_);
	player_.Draw(camera_);

	Model::PostDraw();

	Sprite::PreDraw();
	//チュートリアル文
	ui_->DrawTutorial();
	// エレメントUI
	elementUI_->Draw();
	// ポーズメニュー
	ui_->Draw();
	// リセット
	if (resetHoldTime_ > 0.0f && resetMeterSprite_) {
		// リセットゲージ
		resetMeterSprite_->Draw();
		// 進行率を文字列に変換
		std::string percentText = std::to_string(resetPercent_);

		int digitCount = static_cast<int>(percentText.size());
		// 数字全体の幅を計算して中央揃え
		float totalWidth = digitCount * resetPercentDigitSize_.x + resetPercentSymbolSize_.x + digitCount * resetPercentSpacing_;

		float startX = resetPercentPosition_.x - totalWidth / 2.0f;
		// 各桁の数字を描画
		for (int i = 0; i < digitCount; ++i) {
			int number = percentText[i] - '0';

			Sprite* digitSprite = resetPercentSprites_[i][number];

			digitSprite->SetPosition({startX + i * (resetPercentDigitSize_.x + resetPercentSpacing_), resetPercentPosition_.y});
			digitSprite->SetSize(resetPercentDigitSize_);
			digitSprite->Draw();
		}
		//%を数字に右側に描画
		resetPercentSymbolSprite_->SetPosition({startX + digitCount * (resetPercentDigitSize_.x + resetPercentSpacing_), resetPercentPosition_.y});
		//%の描画
		resetPercentSymbolSprite_->SetSize(resetPercentSymbolSize_);
		resetPercentSymbolSprite_->Draw();
	}

	Sprite::PostDraw();
}
// リセット
void GameScene::Reset() {
	// Rキーの長押しでリセット
	if (Input::GetInstance()->PushKey(DIK_R)) {
		resetHoldTime_ += 1.0f / 60.0f;
		// 長押し時間を0～1の割合に変換
		float rate = resetHoldTime_ / resetRequiredTime_;
		// 進行率を0～1の範囲に制限
		if (rate > 1.0f) {
			rate = 1.0f;
		}
		// 進行率を整数に変換
		resetPercent_ = static_cast<int>(rate * 100.0f);
		// ゲージを左から右へ伸ばす
		resetMeterSprite_->SetSize({resetMeterSize_.x * rate, resetMeterSize_.y});
		// 必要時間まで長押ししたらリセット
		if (resetHoldTime_ >= resetRequiredTime_ && !isResetRequested_) {
			isResetRequested_ = true;
			// 現在のステージを読み直して初期状態に戻す
			LoadStage(currentStageIndex_);
		}
	} else {
		// Rキーを離したらゲージをリセット
		resetHoldTime_ = 0.0f;
		resetPercent_ = 0;
		isResetRequested_ = false;

		resetMeterSprite_->SetSize({0.0f, resetMeterSize_.y});
	}
}
// ステージ読み込み
void GameScene::LoadStage(int index) {
	if (index < 0 || index >= static_cast<int>(stagePaths_.size())) {
		return;
	}

	currentStageIndex_ = index;
	// チュートリアル文を切り替える
	if (ui_) {
		ui_->SetTutorialStage(index + 1);
	}
		csvPath_ = stagePaths_[index];
	strncpy_s(csvPathBuffer_, sizeof(csvPathBuffer_), csvPath_.c_str(), _TRUNCATE);

	if (mapChip_.Initialize(csvPath_, 2.0f)) {
		message_ = "Stage " + std::to_string(index + 1) + " loaded.";
	} else {
		message_ = "Failed to load stage " + std::to_string(index + 1);
	}
	// CSVからプレイヤーの初期位置を取得
	Vector3 spawnPosition;

	if (mapChip_.GetPlayerSpawnPosition(spawnPosition)) {
		player_.SetPosition(spawnPosition);
	} else {
		// スポーン位置が設定されていない場合
		player_.SetPosition({0.0f, 5.0f, 0.0f});
	}
	// プレイヤーの物理状態をリセット
	player_.SetVerticalVelocity(0.0f);
	player_.SetGrounded(false);
	// クリア判定・リセット状態をリセット
	isClearTriggered_ = false;
	isResetRequested_ = false;
	resetHoldTime_ = 0.0f;
	resetPercent_ = 0;

	if (resetMeterSprite_) {
		resetMeterSprite_->SetSize({0.0f, resetMeterSize_.y});
	}
	// エレメント状態もリセット
	if (elementSystem_) {
		elementSystem_->Clear();
	}

	if (player_.GetElement() != ElementType::None) {
		player_.SetElement(ElementType::None);
	}
}
// 終点到達チェック
void GameScene::CheckGoal() {
	if (isClearTriggered_) {
		return;
	}

	if (!mapChip_.HasPlayerReachedGoal(player_)) {
		return;
	}

	isClearTriggered_ = true;
	// ステージ5をクリアしたらタイトルへ戻る
	const int kLastStageIndex = 4;

	if (currentStageIndex_ >= kLastStageIndex) {
		sceneManager_->ChangeScene(SceneType::Title);
		return;
	}
	// それ以外は次のステージへ
	LoadStage(currentStageIndex_ + 1);
}
#pragma region マップエディタ
void GameScene::DrawMapEditor() {
#ifdef _DEBUG

	ImGui::Begin("LEVEL EDITOR");

	// ファイル操作
	ImGui::Text("CSV File");
	ImGui::SetNextItemWidth(260.0f);

	if (ImGui::InputText("##CSVPath", csvPathBuffer_, sizeof(csvPathBuffer_))) {
		csvPath_ = csvPathBuffer_;
	}

	ImGui::SameLine();
	// CSV保存
	if (ImGui::Button("Save")) {
		csvPath_ = csvPathBuffer_;

		if (mapChip_.SaveCSV(csvPath_)) {
			message_ = "Saved successfully.";
		} else {
			message_ = "Failed to save CSV.";
			// 保存に失敗した場合はポップアップを表示
			ImGui::OpenPopup("Save Error");
		}
	}

	if (ImGui::BeginPopupModal("Save Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		ImGui::Text("Cannot save while a Heavy Block has moved.");
		ImGui::Text("Please reload the map.");

		if (ImGui::Button("OK")) {
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}

	ImGui::SameLine();
	// CSV読み込み
	if (ImGui::Button("Load")) {
		csvPath_ = csvPathBuffer_;

		if (mapChip_.LoadCSV(csvPath_)) {

			Vector3 spawnPosition;

			if (mapChip_.GetPlayerSpawnPosition(spawnPosition)) {
				player_.SetPosition(spawnPosition);
				player_.SetVerticalVelocity(0.0f);
				player_.SetGrounded(false);
			}

			message_ = "Loaded successfully.";
		} else {
			message_ = "Failed to load CSV.";
		}
	}

	ImGui::SameLine();
	ImGui::Text("%s", message_.c_str());

	ImGui::Separator();
	// タイルパレット
	ImGui::BeginChild("TilePalette", ImVec2(160.0f, 0.0f), true);

	ImGui::Text("TILE PALETTE");
	ImGui::Separator();
	// 空
	if (ImGui::Selectable("Erase", selectedCellType_ == 0)) {
		selectedCellType_ = 0;
	}
	// 普通ブロック
	if (ImGui::Selectable("Normal Block", selectedCellType_ == 1)) {
		selectedCellType_ = 1;
	}
	// ゴール
	if (ImGui::Selectable("Goal", selectedCellType_ == 2)) {
		selectedCellType_ = 2;
	}
	// プレイヤー初期位置
	if (ImGui::Selectable("Player Spawn", selectedCellType_ == 3)) {
		selectedCellType_ = 3;
	}
	// 可燃ブロック
	if (ImGui::Selectable("Burnable Block", selectedCellType_ == 4)) {
		selectedCellType_ = 4;
	}
	// 網目ブロック
	if (ImGui::Selectable("Mesh Block", selectedCellType_ == 5)) {
		selectedCellType_ = 5;
	}
	// 炎
	if (ImGui::Selectable("Fire", selectedCellType_ == 6)) {
		selectedCellType_ = 6;
	}
	// スイッチ
	if (ImGui::Selectable("Switch", selectedCellType_ == 7)) {
		selectedCellType_ = 7;
	}
	// ドア
	if (ImGui::Selectable("Door", selectedCellType_ == 8)) {
		selectedCellType_ = 8;
	}
	// 小ブロック
	if (ImGui::Selectable("Small Block", selectedCellType_ == 9)) {
		selectedCellType_ = 9;
	}
	// 砕ける石
	if (ImGui::Selectable("Breakable Block", selectedCellType_ == 10)) {
		selectedCellType_ = 10;
	}
	// 重いブロック
	if (ImGui::Selectable("Heavy Block", selectedCellType_ == 11)) {
		selectedCellType_ = 11;
	}
	// 一方向ブロック
	if (ImGui::Selectable("OneWay Right", selectedCellType_ == 12)) {
		selectedCellType_ = 12;
	}
	if (ImGui::Selectable("OneWay Left", selectedCellType_ == 13)) {
		selectedCellType_ = 13;
	}
	if (ImGui::Selectable("OneWay Up", selectedCellType_ == 14)) {
		selectedCellType_ = 14;
	}
	if (ImGui::Selectable("OneWay Down", selectedCellType_ == 15)) {
		selectedCellType_ = 15;
	}

	ImGui::Separator();
	// SwitchとDoorのグループID
	ImGui::Text("Group ID");
	ImGui::SetNextItemWidth(100.0f);
	ImGui::InputInt("##GroupID", &selectedGroupId_);

	// IDの範囲を1～999に制限
	if (selectedGroupId_ < 1) {
		selectedGroupId_ = 1;
	}
	if (selectedGroupId_ > 999) {
		selectedGroupId_ = 999;
	}

	ImGui::TextWrapped("Left Click / Drag : Place");
	ImGui::TextWrapped("Right Click : Erase");

	ImGui::EndChild();

	ImGui::SameLine();

	// マップキャンバス
	ImGui::BeginChild("MapCanvas", ImVec2(0.0f, 0.0f), true, ImGuiWindowFlags_HorizontalScrollbar);

	const int rowCount = mapChip_.GetRowCount();
	const int columnCount = mapChip_.GetColumnCount();
	// マスの大きさ
	const float cellSize = 32.0f;

	if (rowCount > 0 && columnCount > 0) {

		const float canvasWidth = columnCount * cellSize;
		const float canvasHeight = rowCount * cellSize;

		// キャンバスの左上の画面座標
		ImVec2 canvasPos = ImGui::GetCursorScreenPos();
		// マウス操作を受け取る透明なボタン
		ImGui::InvisibleButton("MapGrid", ImVec2(canvasWidth, canvasHeight));

		bool isHovered = ImGui::IsItemHovered();

		ImVec2 mousePos = ImGui::GetMousePos();
		// マウス位置からマス番号を計算
		int mouseColumn = static_cast<int>((mousePos.x - canvasPos.x) / cellSize);
		int mouseRow = static_cast<int>((mousePos.y - canvasPos.y) / cellSize);
		// マウスがマップ内にあるか
		bool isInsideMap = mouseColumn >= 0 && mouseColumn < columnCount && mouseRow >= 0 && mouseRow < rowCount;

		// マウスによる配置・消去
		if (isHovered && isInsideMap) {

			// マス内でのマウス位置
			float localX = mousePos.x - (canvasPos.x + mouseColumn * cellSize);
			float localY = mousePos.y - (canvasPos.y + mouseRow * cellSize);

			// 小ブロックの区画番号
			// 0: 左上  1: 右上
			// 2: 左下  3: 右下
			int quadrant = 0;

			if (localX >= cellSize * 0.5f) {
				quadrant += 1;
			}

			if (localY >= cellSize * 0.5f) {
				quadrant += 2;
			}

			// 左クリック
			if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
				// Erase選択中ならマス全体を消去
				if (selectedCellType_ == 0) {

					mapChip_.SetCell(mouseRow, mouseColumn, 0);

				}
				// 小ブロックを配置
				else if (selectedCellType_ == 9) {

					mapChip_.SetSmallBlock(mouseRow, mouseColumn, quadrant, true);

				}
				// 通常タイルを配置
				else {

					int placeValue = selectedCellType_;

					if (selectedCellType_ == 7) {
						placeValue = 7000 + selectedGroupId_;
					} else if (selectedCellType_ == 8) {
						placeValue = 8000 + selectedGroupId_;
					} else if (selectedCellType_ == 10) {
						placeValue = 7;
					} else if (selectedCellType_ == 11) {
						placeValue = 8;
					} else if (selectedCellType_ >= 12 && selectedCellType_ <= 15) {
						// 12:右→9, 13:左→10, 14:上→11, 15:下→12
						placeValue = selectedCellType_ - 3;
					}

					int currentCell = mapChip_.GetCell(mouseRow, mouseColumn);

					if (currentCell != placeValue) {
						mapChip_.SetCell(mouseRow, mouseColumn, placeValue);
					}
				}
			}
		}
		// マップ描画
		ImDrawList* drawList = ImGui::GetWindowDrawList();

		for (int row = 0; row < rowCount; ++row) {
			for (int column = 0; column < columnCount; ++column) {

				int cell = mapChip_.GetCell(row, column);
				ImU32 color = IM_COL32(55, 55, 55, 255);

				char groupLabel[16] = "";
				const char* label = "";

				switch (cell) {

				case 0:
					color = IM_COL32(55, 55, 55, 255);
					break;

				case 1:
					color = IM_COL32(140, 140, 140, 255);
					label = "N";
					break;

				case 2:
					color = IM_COL32(230, 190, 60, 255);
					label = "G";
					break;

				case 3:
					color = IM_COL32(60, 130, 220, 255);
					label = "P";
					break;

				case 4:
					color = IM_COL32(220, 120, 45, 255);
					label = "B";
					break;

				case 5:
					color = IM_COL32(80, 160, 150, 255);
					label = "M";
					break;

				case 6:
					color = IM_COL32(220, 65, 65, 255);
					label = "F";
					break;
				case 7:
					color = IM_COL32(110, 90, 70, 255);
					label = "R";
					break;
				case 8:
					color = IM_COL32(90, 100, 115, 255);
					label = "H";
					break;
				case 9:
					color = IM_COL32(60, 170, 90, 255);
					label = ">";
					break;
				case 10:
					color = IM_COL32(60, 170, 90, 255);
					label = "<";
					break;
				case 11:
					color = IM_COL32(60, 170, 90, 255);
					label = "^";
					break;
				case 12:
					color = IM_COL32(60, 170, 90, 255);
					label = "v";
					break;
				}

				// スイッチ
				if (cell >= 7001 && cell <= 7999) {
					color = IM_COL32(180, 100, 220, 255);
					std::snprintf(groupLabel, sizeof(groupLabel), "S%d", cell - 7000);
					label = groupLabel;
				}
				// ドア
				else if (cell >= 8001 && cell <= 8999) {
					color = IM_COL32(80, 120, 200, 255);
					std::snprintf(groupLabel, sizeof(groupLabel), "D%d", cell - 8000);
					label = groupLabel;
				}

				ImVec2 cellMin(canvasPos.x + column * cellSize, canvasPos.y + row * cellSize);
				ImVec2 cellMax(cellMin.x + cellSize, cellMin.y + cellSize);
				// マスの背景
				drawList->AddRectFilled(cellMin, cellMax, color);
				// マスの枠線
				drawList->AddRect(cellMin, cellMax, IM_COL32(30, 30, 30, 255));
				// マスの文字
				if (label[0] != '\0') {
					ImVec2 textSize = ImGui::CalcTextSize(label);
					ImVec2 textPos(cellMin.x + (cellSize - textSize.x) * 0.5f, cellMin.y + (cellSize - textSize.y) * 0.5f);
					drawList->AddText(textPos, IM_COL32(255, 255, 255, 255), label);
				}
				// 小ブロックの描画
				for (int quadrant = 0; quadrant < 4; ++quadrant) {

					if (mapChip_.HasSmallBlock(row, column, quadrant)) {

						ImVec2 smallMin = cellMin;
						ImVec2 smallMax = cellMax;

						float halfSize = cellSize * 0.5f;
						// 左右の位置
						if (quadrant % 2 == 1) {
							smallMin.x += halfSize;
						} else {
							smallMax.x -= halfSize;
						}
						// 上下の位置
						if (quadrant >= 2) {
							smallMin.y += halfSize;
						} else {
							smallMax.y -= halfSize;
						}
						// 小ブロックの背景
						drawList->AddRectFilled(smallMin, smallMax, IM_COL32(170, 170, 170, 255));
						// 小ブロックの枠線
						drawList->AddRect(smallMin, smallMax, IM_COL32(30, 30, 30, 255));
					}
				}
			}
		}
		// マウス位置のハイライト
		if (isHovered && isInsideMap) {

			ImVec2 highlightMin(canvasPos.x + mouseColumn * cellSize, canvasPos.y + mouseRow * cellSize);
			ImVec2 highlightMax(highlightMin.x + cellSize, highlightMin.y + cellSize);
			drawList->AddRect(highlightMin, highlightMax, IM_COL32(255, 255, 255, 255), 0.0f, 0, 2.0f);
		}
	}

	ImGui::EndChild();
	ImGui::End();

#endif
}
#pragma endregion
// カメラ移動(デバック用)
void GameScene::UpdateCamera() {
	// マウス中ボタンを押しながらドラッグするとカメラを移動
	if (Input::GetInstance()->IsPressMouse(2)) {
		Input::MouseMove mouseMove = Input::GetInstance()->GetMouseMove();

		const float cameraMoveSpeed = 0.02f;

		camera_.translation_.x += static_cast<float>(mouseMove.lX) * cameraMoveSpeed;
		camera_.translation_.y -= static_cast<float>(mouseMove.lY) * cameraMoveSpeed;
	}
	// マウスホイールでカメラのZ座標を移動
	const int32_t wheel = Input::GetInstance()->GetWheel();
	// ホイールの回転量に応じてカメラのZ座標を移動
	const float zoomSpeed = 0.01f;
	camera_.translation_.z += static_cast<float>(wheel) * zoomSpeed;
	// カメラ行列を更新
	camera_.UpdateMatrix();
	camera_.TransferMatrix();
}
#pragma region ImGui更新
void GameScene::UpdateImGui() {
#ifdef _DEBUG
	// カメラ座標表示
	ImGui::Begin("Camera Info");

	ImGui::Text("Camera Position");
	ImGui::Separator();

	ImGui::Text("X: %.2f", camera_.translation_.x);
	ImGui::Text("Y: %.2f", camera_.translation_.y);
	ImGui::Text("Z: %.2f", camera_.translation_.z);

	ImGui::Separator();

	bool changed = false;

	if (ImGui::DragFloat3("Translation", &camera_.translation_.x, 0.1f, -1000.0f, 1000.0f, "%.2f")) {
		changed = true;
	}

	if (changed) {
		camera_.UpdateMatrix();
		camera_.TransferMatrix();
	}

	ImGui::End();

	// リセットゲージ調整
	ImGui::Begin("Reset Meter");

	ImGui::Text("Position");
	ImGui::DragFloat("Meter X", &resetMeterPosition_.x, 1.0f, 0.0f, 1280.0f, "%.1f");

	ImGui::DragFloat("Meter Y", &resetMeterPosition_.y, 1.0f, 0.0f, 720.0f, "%.1f");

	ImGui::Separator();
	ImGui::Text("Size");

	ImGui::DragFloat("Meter Width", &resetMeterSize_.x, 1.0f, 1.0f, 1280.0f, "%.1f");

	ImGui::DragFloat("Meter Height", &resetMeterSize_.y, 1.0f, 1.0f, 720.0f, "%.1f");

	if (resetMeterSprite_) {
		resetMeterSprite_->SetPosition(resetMeterPosition_);

		// 長押し中は進行率に合わせた幅を反映する
		float rate = resetHoldTime_ / resetRequiredTime_;
		if (rate < 0.0f)
			rate = 0.0f;
		if (rate > 1.0f)
			rate = 1.0f;

		resetMeterSprite_->SetSize({resetMeterSize_.x * rate, resetMeterSize_.y});
	}

	ImGui::End();

	// パーセント表示調整
	ImGui::Begin("Reset Percentage");

	ImGui::Text("Digit Position");

	ImGui::DragFloat("Digit Center X", &resetPercentPosition_.x, 1.0f, 0.0f, 1280.0f, "%.1f");

	ImGui::DragFloat("Digit Center Y", &resetPercentPosition_.y, 1.0f, 0.0f, 720.0f, "%.1f");

	ImGui::Separator();
	ImGui::Text("Digit Size");

	ImGui::DragFloat("Digit Width", &resetPercentDigitSize_.x, 0.5f, 1.0f, 200.0f, "%.1f");

	ImGui::DragFloat("Digit Height", &resetPercentDigitSize_.y, 0.5f, 1.0f, 200.0f, "%.1f");

	ImGui::DragFloat("Digit Spacing", &resetPercentSpacing_, 0.5f, 0.0f, 100.0f, "%.1f");

	ImGui::Separator();
	ImGui::Text("Percent Symbol Offset");

	ImGui::DragFloat("Percent Offset X", &resetPercentSymbolOffset_.x, 0.5f, -200.0f, 200.0f, "%.1f");

	ImGui::DragFloat("Percent Offset Y", &resetPercentSymbolOffset_.y, 0.5f, -200.0f, 200.0f, "%.1f");

	ImGui::Separator();
	ImGui::Text("Percent Symbol Size");

	ImGui::DragFloat("Percent Width", &resetPercentSymbolSize_.x, 0.5f, 1.0f, 200.0f, "%.1f");

	ImGui::DragFloat("Percent Height", &resetPercentSymbolSize_.y, 0.5f, 1.0f, 200.0f, "%.1f");

	ImGui::End();
#endif
}
#pragma endregion
// プレイヤーのワールド座標をスクリーンへ変換
Vector2 GameScene::GetPlayerScreenPosition() {
	// ゲーム画面のサイズ
	const float screenWidth = 1280.0f;
	const float screenHeight = 720.0f;
	// プレイヤーのワールド座標
	const Vector3& playerPosition = player_.GetPosition();
	// ビュー行列 × プロジェクション行列
	Matrix4x4 viewProjection = MyMath::MatrixMultiply(camera_.matView, camera_.matProjection);
	// クリップ座標を計算
	float clipX = playerPosition.x * viewProjection.m[0][0] + playerPosition.y * viewProjection.m[1][0] + playerPosition.z * viewProjection.m[2][0] + viewProjection.m[3][0];
	float clipY = playerPosition.x * viewProjection.m[0][1] + playerPosition.y * viewProjection.m[1][1] + playerPosition.z * viewProjection.m[2][1] + viewProjection.m[3][1];
	float clipW = playerPosition.x * viewProjection.m[0][3] + playerPosition.y * viewProjection.m[1][3] + playerPosition.z * viewProjection.m[2][3] + viewProjection.m[3][3];
	// カメラの後ろにある場合
	if (clipW <= 0.0001f) {
		return {-10000.0f, -10000.0f};
	}
	// NDC座標に変換
	float ndcX = clipX / clipW;
	float ndcY = clipY / clipW;
	// スクリーン座標に変換
	Vector2 screenPosition;
	screenPosition.x = (ndcX + 1.0f) * 0.5f * screenWidth;
	screenPosition.y = (1.0f - ndcY) * 0.5f * screenHeight;

	return screenPosition;
}