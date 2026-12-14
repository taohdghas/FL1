#include "MapChip.h"
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// デストラクタ
MapChip::~MapChip() { Finalize(); }
// 初期化
bool MapChip::Initialize(const std::string& csvPath, float blockSize) {
	blockSize_ = blockSize;
	return LoadCSV(csvPath);
}
// 更新
void MapChip::Update() {
	//重いブロックの落下処理
	UpdateHeavyBlocks();

	for (size_t row = 0; row < blocks_.size(); ++row) {
		for (size_t column = 0; column < blocks_[row].size(); ++column) {

			Block* block = blocks_[row][column].get();

			if (block == nullptr || !block->IsActive()) {
				continue;
			}
			// 崩壊時間が経過した砕ける石を削除
			if (block->IsBreakFinished()) {
				blocks_[row][column].reset();
				mapData_[row][column] = 0;
				continue;
			}
			// ブロックの位置・ワールド行列を更新
			block->Update();
		}
	}
}
// 描画
void MapChip::Draw(const Camera& camera) {
	for (auto& row : blocks_) {
		for (auto& block : row) {
			if (block) {
				block->Draw(camera);
			}
		}
	}
	// 火のギミック描画
	for (auto& row : fires_) {
		for (auto& fire : row) {
			if (fire) {
				fire->Draw(camera);
			}
		}
	}
	// スイッチ描画
	for (auto& row : switches_) {
		for (auto& sw : row) {
			if (sw) {
				sw->Draw(camera);
			}
		}
	}

	// 扉描画
	for (auto& row : doors_) {
		for (auto& door : row) {
			if (door) {
				door->Draw(camera);
			}
		}
	}
	// 小ブロック描画
	for (auto& row : smallBlocks_) {
		for (auto& cell : row) {
			for (auto& block : cell) {
				if (block) {
					block->Draw(camera);
				}
			}
		}
	}
}
// 終了処理
void MapChip::Finalize() {
	blocks_.clear();
	mapData_.clear();
	fires_.clear();
	smallBlockData_.clear();
	smallBlocks_.clear();
	playerSpawnPosition_ = {};
	hasPlayerSpawnPosition_ = false;
	hasGoal_ = false;
}
// CSV保存
bool MapChip::SaveCSV(const std::string& csvPath) {
	//重いブロックを動かした場合は保存しない
	if (hasMovedHeavyBlock_) {
		return false;
	}

	std::ofstream file(csvPath);

	if (!file.is_open()) {
		return false;
	}
	// 通常マップの内容を書き込む
	for (size_t row = 0; row < mapData_.size(); ++row) {
		for (size_t column = 0; column < mapData_[row].size(); ++column) {
			file << mapData_[row][column];

			if (column + 1 < mapData_[row].size()) {
				file << ',';
			}
		}

		file << '\n';
	}
	// 小ブロックの情報を書き込む
	file << "#SMALL_BLOCKS\n";

	for (size_t row = 0; row < smallBlockData_.size(); ++row) {
		for (size_t column = 0; column < smallBlockData_[row].size(); ++column) {
			for (int quadrant = 0; quadrant < 4; ++quadrant) {

				if (smallBlockData_[row][column][quadrant]) {
					file << row << ',' << column << ',' << quadrant << '\n';
				}
			}
		}
	}

	return file.good();
}
// CSV読み込み
bool MapChip::LoadCSV(const std::string& csvPath) {
	std::ifstream file(csvPath);

	if (!file.is_open()) {
		return false;
	}

	std::vector<std::vector<int>> newMapData;
	std::string line;
	// 小ブロックの配置情報
	std::vector<std::array<int, 3>> newSmallBlockData;
	// 小ブロック情報を読み込んでいるか
	bool readingSmallBlocks = false;
	// プレイヤー開始位置が複数ないか確認
	int spawnCount = 0;

	while (std::getline(file, line)) {
		// 小ブロック情報の開始位置
		if (line == "#SMALL_BLOCKS") {
			if (readingSmallBlocks) {
				return false;
			}

			readingSmallBlocks = true;
			continue;
		}
		// 空行は無視
		if (line.empty()) {
			continue;
		}
		// 小ブロック情報を読み込む
		if (readingSmallBlocks) {

			std::stringstream ss(line);

			int row, column, quadrant;
			char comma1, comma2;
			char extra;

			if (!(ss >> row >> comma1 >> column >> comma2 >> quadrant) || comma1 != ',' || comma2 != ',' || (ss >> extra)) {
				return false;
			}

			newSmallBlockData.push_back({row, column, quadrant});
			continue;
		}

		std::vector<int> rowData;
		std::stringstream ss(line);
		std::string cell;

		while (std::getline(ss, cell, ',')) {
			// CSVの値を整数に変換
			std::stringstream cellStream(cell);
			int value = -1;
			char extra = '\0';

			if (!(cellStream >> value) || (cellStream >> extra)) {
				return false;
			}

			// 0: 空きマス
			// 1: 通常ブロック
			// 2: ゴール
			// 3: プレイヤー開始位置
			// 4: 燃えるブロック
			// 5: 網目状ブロック
			// 6: 火のギミック
			// 7: 砕ける石
			// 8:重いブロック
			// 9～12: 一方通行ブロック
			// 7001～7999: スイッチ
			// 8001～8999: ドア
			bool isValidValue = (value >= 0 && value <= 12) || (value >= 7001 && value <= 7999) || (value >= 8001 && value <= 8999);

			if (!isValidValue) {
				return false;
			}
			// プレイヤー開始位置の数を確認
			if (value == 3) {
				spawnCount++;

				// 開始位置は1つだけ
				if (spawnCount > 1) {
					return false;
				}
			}

			rowData.push_back(value);
		}

		if (rowData.empty()) {
			return false;
		}
		// 全行の列数が一致しているか確認
		if (!newMapData.empty() && rowData.size() != newMapData[0].size()) {
			return false;
		}

		newMapData.push_back(rowData);
	}

	file.close();

	if (newMapData.empty()) {
		return false;
	}
	// 小ブロックの配置情報を検証
	for (const auto& entry : newSmallBlockData) {

		int row = entry[0];
		int column = entry[1];
		int quadrant = entry[2];
		// マップ範囲と区画番号の確認
		if (row < 0 || row >= static_cast<int>(newMapData.size()) || column < 0 || column >= static_cast<int>(newMapData[row].size()) || quadrant < 0 || quadrant >= 4) {
			return false;
		}
		// 通常サイズのブロックと共存できない
		int value = newMapData[row][column];

		if (value == 1 || value == 2 || value == 4 || value == 5 || value == 7 || value == 8 || (value >= 9 && value <= 12)) {
			return false;
		}
	}
	// CSV読み込み成功。マップデータを更新
	mapData_ = std::move(newMapData);
	// 重いブロックを押したフラグをリセット
	hasMovedHeavyBlock_ = false;
	// CSV読み込み時はマップ全体を再構築
	blocks_.clear();
	fires_.clear();
	switches_.clear();
	doors_.clear();
	smallBlockData_.clear();
	smallBlocks_.clear();

	blocks_.resize(mapData_.size());
	fires_.resize(mapData_.size());
	switches_.resize(mapData_.size());
	doors_.resize(mapData_.size());
	smallBlockData_.resize(mapData_.size());
	smallBlocks_.resize(mapData_.size());

	hasGoal_ = false;

	for (size_t row = 0; row < mapData_.size(); ++row) {
		blocks_[row].resize(mapData_[row].size());
		fires_[row].resize(mapData_[row].size());
		switches_[row].resize(mapData_[row].size());
		doors_[row].resize(mapData_[row].size());
		smallBlockData_[row].resize(mapData_[row].size());
		smallBlocks_[row].resize(mapData_[row].size());

		for (size_t column = 0; column < mapData_[row].size(); ++column) {
			// 小ブロックの配置データを初期化
			for (int quadrant = 0; quadrant < 4; ++quadrant) {
				smallBlockData_[row][column][quadrant] = false;
				smallBlocks_[row][column][quadrant].reset();
			}
			// 終点が存在するかチェック
			if (mapData_[row][column] == 2) {
				hasGoal_ = true;
			}

			UpdateBlock(static_cast<int>(row), static_cast<int>(column));
		}
	}
	// 小ブロックを生成
	for (const auto& entry : newSmallBlockData) {

		int row = entry[0];
		int column = entry[1];
		int quadrant = entry[2];

		if (!SetSmallBlock(row, column, quadrant, true)) {
			return false;
		}
	}
	// プレイヤー開始位置を更新
	UpdatePlayerSpawnPosition();

	return true;
}
// マスの値を変更
bool MapChip::SetCell(int row, int column, int value) {
	// 範囲チェック
	if (row < 0 || row >= static_cast<int>(mapData_.size())) {
		return false;
	}
	if (column < 0 || column >= static_cast<int>(mapData_[row].size())) {
		return false;
	}
	// 値の範囲チェック
	bool isValidValue = (value >= 0 && value <= 12) || (value >= 7001 && value <= 7999) || (value >= 8001 && value <= 8999);

	if (!isValidValue) {
		return false;
	}
	// 小ブロックが存在するか確認
	bool hasSmallBlock = false;

	for (int quadrant = 0; quadrant < 4; ++quadrant) {
		if (smallBlockData_[row][column][quadrant]) {
			hasSmallBlock = true;
			break;
		}
	}
	// 小ブロックがあるマスには別のブロックを配置できない
	if (value != 0 && hasSmallBlock) {
		return false;
	}
	// Eraseの場合、小ブロックもすべて消去
	if (value == 0) {
		for (int quadrant = 0; quadrant < 4; ++quadrant) {
			smallBlocks_[row][column][quadrant].reset();
			smallBlockData_[row][column][quadrant] = false;
		}
	}
	// プレイヤー開始位置は1つだけにする
	if (value == 3) {
		for (size_t r = 0; r < mapData_.size(); ++r) {
			for (size_t c = 0; c < mapData_[r].size(); ++c) {
				if (mapData_[r][c] == 3) {
					mapData_[r][c] = 0;
					UpdateBlock(static_cast<int>(r), static_cast<int>(c));
				}
			}
		}
	}
	// 値が変わらなければ何もしない
	if (mapData_[row][column] == value) {
		UpdatePlayerSpawnPosition();
		return true;
	}
	// マップデータを変更
	mapData_[row][column] = value;
	// 終点フラグを再計算
	hasGoal_ = false;

	for (auto& rowData : mapData_) {
		for (int v : rowData) {
			if (v == 2) {
				hasGoal_ = true;
				break;
			}
		}

		if (hasGoal_) {
			break;
		}
	}
	// 変更したマスのブロックを更新
	UpdateBlock(row, column);
	// プレイヤー開始位置を更新
	UpdatePlayerSpawnPosition();

	return true;
}
// 小ブロックの配置・削除
bool MapChip::SetSmallBlock(int row, int column, int quadrant, bool place) {
	// マスの範囲チェック
	if (row < 0 || row >= static_cast<int>(mapData_.size())) {
		return false;
	}
	if (column < 0 || column >= static_cast<int>(mapData_[row].size())) {
		return false;
	}
	// 区画番号の範囲チェック
	if (quadrant < 0 || quadrant >= 4) {
		return false;
	}
	// 配置する場合
	if (place) {
		// すでに何か配置されているマスには小ブロックを配置しない
		if (mapData_[row][column] != 0) {
			return false;
		}
		// すでに配置されている場合は何もしない
		if (smallBlockData_[row][column][quadrant]) {
			return true;
		}
		// マスの中心位置
		const float centerX = static_cast<float>(column) * blockSize_;
		const float centerY = static_cast<float>(static_cast<int>(mapData_.size()) - 1 - row) * blockSize_;
		// 4区画それぞれの中心位置を計算
		float offsetX = (quadrant % 2 == 0) ? -blockSize_ * 0.25f : blockSize_ * 0.25f;
		float offsetY = (quadrant < 2) ? blockSize_ * 0.25f : -blockSize_ * 0.25f;

		Vector3 position{centerX + offsetX, centerY + offsetY, 0.0f};
		// 小ブロックを生成
		smallBlocks_[row][column][quadrant] = std::make_unique<Block>();
		smallBlocks_[row][column][quadrant]->Initialize(position, false, BlockType::Normal, Vector3{0.5f, 0.5f, 1.0f});
		smallBlockData_[row][column][quadrant] = true;
	}
	// 削除する場合
	else {

		smallBlocks_[row][column][quadrant].reset();
		smallBlockData_[row][column][quadrant] = false;
	}

	return true;
}
// 指定した区画に小ブロックがあるか取得
bool MapChip::HasSmallBlock(int row, int column, int quadrant) const {

	if (row < 0 || row >= static_cast<int>(smallBlockData_.size())) {
		return false;
	}
	if (column < 0 || column >= static_cast<int>(smallBlockData_[row].size())) {
		return false;
	}
	if (quadrant < 0 || quadrant >= 4) {
		return false;
	}

	return smallBlockData_[row][column][quadrant];
}
// マスの値を取得
int MapChip::GetCell(int row, int column) {
	if (row < 0 || row >= static_cast<int>(mapData_.size())) {
		return 0;
	}

	if (column < 0 || column >= static_cast<int>(mapData_[row].size())) {
		return 0;
	}

	return mapData_[row][column];
}
// 列数を取得
int MapChip::GetColumnCount() {
	if (mapData_.empty()) {
		return 0;
	}

	return static_cast<int>(mapData_[0].size());
}
// プレイヤー開始位置を取得
bool MapChip::GetPlayerSpawnPosition(Vector3& position) {
	if (!hasPlayerSpawnPosition_) {
		return false;
	}

	position = playerSpawnPosition_;
	return true;
}
// 指定したマスのブロックだけ更新
void MapChip::UpdateBlock(int row, int column) {

	const int value = mapData_[row][column];
	// 範囲チェック
	blocks_[row][column].reset();
	fires_[row][column].reset();
	switches_[row][column].reset();
	doors_[row][column].reset();
	// 空きマスまたはプレイヤー開始位置
	if (value == 0 || value == 3) {
		return;
	}
	// マスの位置を計算
	Vector3 position{static_cast<float>(column) * blockSize_, static_cast<float>(static_cast<int>(mapData_.size()) - 1 - row) * blockSize_, 0.0f};
	// 火のギミックを生成
	if (value == 6) {
		fires_[row][column] = std::make_unique<Fire>();
		fires_[row][column]->Initialize(position, blockSize_);
		return;
	}
	// スイッチ
	if (value >= 7001 && value <= 7999) {
		int groupId = value - 7000;
		switches_[row][column] = std::make_unique<Switch>();
		switches_[row][column]->Initialize(position, groupId, blockSize_);
		return;
	}
	// ドア
	if (value >= 8001 && value <= 8999) {
		int groupId = value - 8000;
		doors_[row][column] = std::make_unique<Door>();
		doors_[row][column]->Initialize(position, groupId, blockSize_);
		return;
	}
	// ブロックの種類とゴール判定を決定
	BlockType type = BlockType::Normal;
	OneWayDirection direction = OneWayDirection::Right;
	bool isGoal = false;

	if (value == 1) {
		// 通常ブロック
		type = BlockType::Normal;
	} else if (value == 2) {
		// ゴール
		type = BlockType::Normal;
		isGoal = true;
	} else if (value == 4) {
		// 燃えるブロック
		type = BlockType::Burnable;
	} else if (value == 5) {
		// 網目状ブロック
		type = BlockType::Mesh;
	} else if (value == 7) {
	    // 砕ける石
		type = BlockType::Breakable;
	} else if (value == 8) {
		// 重いブロック
		type = BlockType::Heavy;
	} else if (value >= 9 && value <= 12) {
		type = BlockType::OneWay;
		if (value == 9)
			direction = OneWayDirection::Right;
		if (value == 10)
			direction = OneWayDirection::Left;
		if (value == 11)
			direction = OneWayDirection::Up;
		if (value == 12)
			direction = OneWayDirection::Down;
	} else {
		return;
	}
	// 既存ブロックの種類とゴール判定が同じなら何もしない
	if (blocks_[row][column] && blocks_[row][column]->GetType() == type && blocks_[row][column]->IsGoal() == isGoal && blocks_[row][column]->GetDirection() == direction) {
		return;
	}


	// 種類が違う場合は作り直す
	blocks_[row][column].reset();
	blocks_[row][column] = std::make_unique<Block>();
	blocks_[row][column]->Initialize(position, isGoal, type, Vector3{1.0f, 1.0f, 1.0f}, direction);
}
// プレイヤー開始位置を更新
void MapChip::UpdatePlayerSpawnPosition() {
	hasPlayerSpawnPosition_ = false;

	for (size_t row = 0; row < mapData_.size(); ++row) {
		for (size_t column = 0; column < mapData_[row].size(); ++column) {

			if (mapData_[row][column] == 3) {

				playerSpawnPosition_ = {static_cast<float>(column) * blockSize_, static_cast<float>(static_cast<int>(mapData_.size()) - 1 - static_cast<int>(row)) * blockSize_, 0.0f};

				hasPlayerSpawnPosition_ = true;
				return;
			}
		}
	}
}
// 重いブロックが移動したかを更新
void MapChip::UpdateHeavyBlocks() {
	const float gravity = 0.02f; 
	const float epsilon = 0.0001f;

	for (size_t row = 0; row < blocks_.size(); ++row) {
		for (size_t column = 0; column < blocks_[row].size(); ++column) {

			Block* block = blocks_[row][column].get();

			if (block == nullptr || !block->IsActive()) {
				continue;
			}
			// 重いブロック以外は対象外
			if (block->GetType() != BlockType::Heavy) {
				continue;
			}

			Vector3 pos = block->GetPosition();
			const Vector3 prevPos = pos;
			const Vector3 half = block->GetHalfSize();
			// 重力を適用
			float velocity = block->GetVerticalVelocity();
			velocity -= gravity;
			// 落下後の仮位置
			pos.y += velocity;

			bool grounded = false;
			float landingY = pos.y;
			// 他のブロックとの衝突判定
			for (size_t checkRow = 0; checkRow < blocks_.size(); ++checkRow) {
				for (size_t checkColumn = 0; checkColumn < blocks_[checkRow].size(); ++checkColumn) {

					Block* other = blocks_[checkRow][checkColumn].get();

					if (other == nullptr || !other->IsActive() || other == block || other->IsGoal()) {
						continue;
					}

					const Vector3 otherPos = other->GetPosition();
					const Vector3 otherHalf = other->GetHalfSize();
					// X・Z方向で重なっているか
					const bool overlapX = std::abs(pos.x - otherPos.x) < half.x + otherHalf.x;

					const bool overlapZ = std::abs(pos.z - otherPos.z) < half.z + otherHalf.z;

					if (!overlapX || !overlapZ) {
						continue;
					}
					// 下向きに移動して、ブロックの上面を通過したか
					const float otherTop = otherPos.y + otherHalf.y;
					const float prevBottom = prevPos.y - half.y;
					const float nextBottom = pos.y - half.y;

					const bool hitFloor = velocity < 0.0f && prevBottom >= otherTop - epsilon && nextBottom <= otherTop;

					if (hitFloor) {
						const float candidateY = otherTop + half.y;
						// 最も高い位置に着地する
						if (!grounded || candidateY > landingY) {
							landingY = candidateY;
							grounded = true;
						}
					}
				}
			}
			// 小ブロックとの着地判定
			for (size_t checkRow = 0; checkRow < smallBlocks_.size(); ++checkRow) {
				for (size_t checkColumn = 0; checkColumn < smallBlocks_[checkRow].size(); ++checkColumn) {
					for (int quadrant = 0; quadrant < 4; ++quadrant) {

						Block* other = smallBlocks_[checkRow][checkColumn][quadrant].get();

						if (other == nullptr || !other->IsActive()) {
							continue;
						}

						const Vector3 otherPos = other->GetPosition();
						const Vector3 otherHalf = other->GetHalfSize();
						// X・Z方向で重なっているか
						const bool overlapX = std::abs(pos.x - otherPos.x) < half.x + otherHalf.x;
						const bool overlapZ = std::abs(pos.z - otherPos.z) < half.z + otherHalf.z;

						if (!overlapX || !overlapZ) {
							continue;
						}

						const float otherTop = otherPos.y + otherHalf.y;
						const float prevBottom = prevPos.y - half.y;
						const float nextBottom = pos.y - half.y;
						// 上から落下して小ブロックに着地
						const bool hitFloor = velocity < 0.0f && prevBottom >= otherTop - epsilon && nextBottom <= otherTop;

						if (hitFloor) {
							const float candidateY = otherTop + half.y;

							if (!grounded || candidateY > landingY) {
								landingY = candidateY;
								grounded = true;
							}
						}
					}
				}
			}
			// ドアとの着地判定
			for (size_t checkRow = 0; checkRow < doors_.size(); ++checkRow) {
				for (size_t checkColumn = 0; checkColumn < doors_[checkRow].size(); ++checkColumn) {

					Door* door = doors_[checkRow][checkColumn].get();
					// 存在しないドア、開いているドアは無視
					if (door == nullptr || door->IsOpen()) {
						continue;
					}

					const Vector3 doorPos = door->GetPosition();
					const Vector3 doorHalf = door->GetHalfSize();
					// X・Z方向で重なっているか
					const bool overlapX = std::abs(pos.x - doorPos.x) < half.x + doorHalf.x;
					const bool overlapZ = std::abs(pos.z - doorPos.z) < half.z + doorHalf.z;

					if (!overlapX || !overlapZ) {
						continue;
					}

					const float doorTop = doorPos.y + doorHalf.y;
					const float prevBottom = prevPos.y - half.y;
					const float nextBottom = pos.y - half.y;
					// 上から落下してドアに着地
					const bool hitFloor = velocity < 0.0f && prevBottom >= doorTop - epsilon && nextBottom <= doorTop;

					if (hitFloor) {
						const float candidateY = doorTop + half.y;

						if (!grounded || candidateY > landingY) {
							landingY = candidateY;
							grounded = true;
						}
					}
				}
			}
			// 着地した場合
			if (grounded) {
				pos.y = landingY;
				velocity = 0.0f;
			}

			block->SetPosition(pos);
			block->SetVerticalVelocity(velocity);
		}
	}
}
// 砕ける石のトリガー判定
void MapChip::UpdateBreakableTrigger(const Vector3& pos, const Vector3& playerHalf, ElementType playerElement, bool grounded) {
	// 石エレメントで接地している時だけ
	if (playerElement != ElementType::Stone || !grounded) {
		return;
	}
	// 足元が上面に接しているとみなす許容値
	const float footTolerance = 0.05f;
	const float playerBottom = pos.y - playerHalf.y;

	for (size_t row = 0; row < blocks_.size(); ++row) {
		for (size_t column = 0; column < blocks_[row].size(); ++column) {

			Block* block = blocks_[row][column].get();

			if (block == nullptr || !block->IsActive()) {
				continue;
			}
			if (block->GetType() != BlockType::Breakable) {
				continue;
			}
			// ブロックの位置と半サイズを取得
			const Vector3 blockPos = block->GetPosition();
			const Vector3 blockHalf = block->GetHalfSize();
			// X・Z方向に少しでも重なっているか
			const bool overlapX = std::abs(pos.x - blockPos.x) < (playerHalf.x + blockHalf.x);
			const bool overlapZ = std::abs(pos.z - blockPos.z) < (playerHalf.z + blockHalf.z);
			if (!overlapX || !overlapZ) {
				continue;
			}
			// 足元がブロック上面付近にあるか
			const float blockTop = blockPos.y + blockHalf.y;
			if (std::abs(playerBottom - blockTop) <= footTolerance) {
				block->StartBreaking();
			}
		}
	}
}