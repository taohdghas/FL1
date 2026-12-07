#pragma once
#include <KamataEngine.h>
#include <chrono>

using namespace KamataEngine;

//ブロック種類
enum class BlockType {
	Normal,//通常
	Burnable,//可燃物
	Mesh,//網目状
	Breakable, //砕ける石
	Heavy,//重いブロック
	OneWay,    // 一方通行
};

//一方向ブロックの通過できる向き
enum class OneWayDirection {
	Up,    // 上
	Down,  // 下
	Left,  // 左
	Right, // 右
};

class Block {
public:
	Block() = default;
	~Block();

	//初期化
	void Initialize(const Vector3& position, bool isGoal = false, BlockType type = BlockType::Normal, Vector3 scale = {1.0f, 1.0f, 1.0f}, OneWayDirection direction = OneWayDirection::Right);
    //共有モデル解放
	static void FinalizeModels();
	//更新
	void Update();
	//描画
	void Draw(const Camera& camera);
	//燃やす
	void Burn();
	//壊れる石の処理
	void StartBreaking();
	//石の崩壊完了
	bool IsBreakFinished();
	//燃えるブロックか判定
	bool IsBurnable()const { return type_ == BlockType::Burnable; }
	//ブロックが有効か判定
	bool IsActive() const{ return isActive_; }
	//位置を設定
	void SetPosition(const Vector3& position) { position_ = position; }
	//垂直速度を設定
	void SetVerticalVelocity(float velocity) { verticalVelocity_ = velocity; }
	const Vector3& GetPosition()const { return position_; }//位置を取得
	//ブロックの半サイズを返す
	const Vector3& GetHalfSize() const { return halfSize_; }
	float GetVerticalVelocity() const { return verticalVelocity_; } // 垂直速度を取得
	//ブロック種類を取得
	BlockType GetType() const { return type_; }
	//一方向ブロックの向きを取得
	OneWayDirection GetDirection() const { return direction_; }
	// 終点ブロックか
	bool IsGoal() const { return isGoal_; }

private:
	//種類ごとの共有モデル
	static Model* normalModel_; //通常ブロック
	static Model* burnableModel_; //燃えるブロック
	static Model* goalModel_;     //ゴールブロック
	static Model* meshModel_;     //網目状ブロック
	static Model* breakableModel_; //砕ける石ブロック
	static Model* heavyModel_;     //重いブロック
	static Model* onewayModel_;    // 一方通行ブロック
	static constexpr float kBreakDuration = 0.8f;//崩壊までの時間(秒)
	WorldTransform worldTransform_{};
	BlockType type_ = BlockType::Normal;
	OneWayDirection direction_ = OneWayDirection::Right;
	Vector3 position_{};
	Vector3 halfSize_{0.5f, 0.5f, 0.5f};
	//崩壊開始時刻
	std::chrono::steady_clock::time_point breakStartTime_;
	//重いブロックの垂直速度
	float verticalVelocity_ = 0.0f;
	bool isInitialized_ = false;
	bool isActive_ = true;//ブロックが存在しているか
	bool isGoal_ = false;
	bool isBreaking_ = false; //砕ける石が崩壊中か
};