#include "Block.h"
#include "MyMath.h"

using namespace KamataEngine;

// 共有モデル実体
Model* Block::normalModel_ = nullptr;
Model* Block::burnableModel_ = nullptr;
Model* Block::goalModel_ = nullptr;
Model* Block::meshModel_ = nullptr;
Model* Block::breakableModel_ = nullptr;
Model* Block::heavyModel_ = nullptr;

Block::~Block() {}
//初期化
void Block::Initialize(const Vector3& position, bool isGoal, BlockType type,Vector3 scale) {
	position_ = position;
	type_ = type;
	isActive_ = true;
    isGoal_ = isGoal;
    // 通常
    if (normalModel_ == nullptr) {
        normalModel_ = Model::CreateFromOBJ("cube");
    }
    // 燃える
    if (burnableModel_ == nullptr) {
        burnableModel_ = Model::CreateFromOBJ("burn");
    }
    // 網目状
	if (meshModel_ == nullptr) {
        meshModel_ = Model::CreateFromOBJ("mesh");
	}
    // ゴール
    if (isGoal_) {
        goalModel_ = Model::CreateFromOBJ("cube");
    }
	// 砕ける石
	if (breakableModel_ == nullptr) {
		breakableModel_ = Model::CreateFromOBJ("breakable");
	}
	// 重いブロック
	if (heavyModel_ == nullptr) {
		heavyModel_ = Model::CreateFromOBJ("heavy");
	}


	worldTransform_.Initialize();
	// 見た目は元のサイズのまま
	worldTransform_.scale_ = scale;
	worldTransform_.translation_ = position_;
	worldTransform_.matWorld_ = MyMath::MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
	// 衝突判定のAABBはグリッド1マス分に合わせる
	halfSize_ = {1.0f * scale.x, 1.0f * scale.y, 1.0f * scale.z};

	isInitialized_ = true;
}
//共有モデル解放
void Block::FinalizeModels() { 
	delete normalModel_;
	delete burnableModel_;
	delete meshModel_;
	delete goalModel_;
	delete breakableModel_;
	delete heavyModel_;
	normalModel_ = nullptr;
	burnableModel_ = nullptr;
	meshModel_ = nullptr;
	goalModel_ = nullptr;
	breakableModel_ = nullptr;
	heavyModel_ = nullptr;
}
// 更新
void Block::Update() {
	if (!isInitialized_ || !isActive_) {
		return;
	}

	worldTransform_.translation_ = position_;
	worldTransform_.matWorld_ = MyMath::MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}
// 描画
void Block::Draw(const Camera& camera) {
	if (!isInitialized_ || !isActive_ ) {
		return;
	}
	//ブロックの種類に応じてモデルを選択
	Model* drawModel = nullptr;
	
	switch (type_) {
	case BlockType::Normal://通常
		drawModel = normalModel_;
		break;
	case BlockType::Burnable://可燃物
		drawModel = burnableModel_;
		break;
	case BlockType::Mesh: //網目状
		drawModel = meshModel_;
		break;
	case BlockType::Breakable: //砕ける石
		drawModel = breakableModel_;
		break;
	case BlockType::Heavy: // 重いブロック
		drawModel = heavyModel_;
		break;
	}
	if (drawModel != nullptr) {
		drawModel->Draw(worldTransform_, camera);
	}
}
// 燃える
void Block::Burn() {
	// 燃えるブロック以外は燃えない
	if (!IsBurnable()) {
		return;
	}
	isActive_ = false;
}
// 崩壊開始
void Block::StartBreaking() {
	// 砕ける石以外は対象外
	if (type_ != BlockType::Breakable) {
		return;
	}
	// すでに崩壊中なら何もしない
	if (isBreaking_) {
		return;
	}

	isBreaking_ = true;
	breakStartTime_ = std::chrono::steady_clock::now();
}
// 崩壊完了判定
bool Block::IsBreakFinished(){
	if (!isBreaking_) {
		return false;
	}

	auto now = std::chrono::steady_clock::now();

	float elapsed = std::chrono::duration<float>(now - breakStartTime_).count();

	return elapsed >= kBreakDuration;
}