#include "Player.h"
#include "MyMath.h"
#include <KamataEngine.h>

using namespace KamataEngine;

Player::~Player() {
	delete model_;
	model_ = nullptr;
}

void Player::Initialize(const Vector3& position) {
	position_ = position;
	previousPosition_ = position;
	verticalVelocity_ = 0.0f;
	isGrounded_ = false;

	model_ = Model::CreateFromOBJ("cube");

	worldTransform_.Initialize();
	normalScale_ = {1.0f, 1.0f, 1.0f};
	worldTransform_.scale_ = normalScale_;
	halfSize_ = {1.0f * worldTransform_.scale_.x, 1.0f * worldTransform_.scale_.y, 1.0f * worldTransform_.scale_.z};
	worldTransform_.translation_ = position_;
	worldTransform_.matWorld_ = MyMath::MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();

	isInitialized_ = true;
	// 現在のエレメントを初期化
	currentElement_ = ElementType::None;
	// オブジェクトカラーを初期化
	objectColor_.Initialize();
	objectColor_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});
}

void Player::Update() {
	if (!isInitialized_) {
		return;
	}

	// 衝突判定で前フレームの位置と比較するため、移動前の座標を保存
	previousPosition_ = position_;

	Input* input = Input::GetInstance();

	//石属性による移動速度の調整
	float currentMoveSpeed = moveSpeed_;
	if (currentElement_ == ElementType::Stone) {
		currentMoveSpeed *= 0.7f;
	}
	if (input->PushKey(DIK_A) || input->PushKey(DIK_LEFT)) {
		position_.x -= currentMoveSpeed;
	}
	if (input->PushKey(DIK_D) || input->PushKey(DIK_RIGHT)) {
		position_.x += currentMoveSpeed;
	}
	// 地面に接地しているときとプレイヤーが水状態でない場合にジャンプ可能
	if (isGrounded_ && currentElement_ != ElementType::Water && currentElement_ != ElementType::Gas && input->TriggerKey(DIK_SPACE)) {
		verticalVelocity_ = jumpPower_;
		isGrounded_ = false;
	}
	//気体状態なら上昇それ以外なら重力
	if (currentElement_ == ElementType::Gas) {
		verticalVelocity_ = gasRiseSpeed_;
	} else {
		verticalVelocity_ -= gravity_;
	}
	
	position_.y += verticalVelocity_;

	worldTransform_.translation_ = position_;
	worldTransform_.matWorld_ = MyMath::MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void Player::Draw(const Camera& camera) {
	if (!isInitialized_ || model_ == nullptr) {
		return;
	}
	model_->Draw(worldTransform_, camera,&objectColor_);
}

const Vector3& Player::GetPosition() const { return position_; }
const Vector3& Player::GetPreviousPosition() const { return previousPosition_; }
const Vector3& Player::GetHalfSize() const { return halfSize_; }
float Player::GetVerticalVelocity() const { return verticalVelocity_; }
bool Player::IsGrounded() const { return isGrounded_; }
ElementType Player::GetElement() const { return currentElement_; }
void Player::SetPosition(const Vector3& position) {
	position_ = position;
	previousPosition_ = position;
	// 衝突補正後も同じフレームで描画位置に反映する
	worldTransform_.translation_ = position_;
	worldTransform_.matWorld_ = MyMath::MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}
void Player::SetVerticalVelocity(float velocity) { verticalVelocity_ = velocity; }
void Player::SetGrounded(bool grounded) { isGrounded_ = grounded; }
void Player::SetElement(ElementType element) { 
	currentElement_ = element; 

	// 変更前の当たり判定サイズを保存
	Vector3 oldHalfSize = halfSize_;

	// 水なら縮小、それ以外なら通常サイズ
	if (element == ElementType::Water) {
		worldTransform_.scale_ = {normalScale_.x * waterScaleRate_, normalScale_.y * waterScaleRate_, normalScale_.z * waterScaleRate_};
	} else {
		worldTransform_.scale_ = normalScale_;
	}

	// 当たり判定を更新
	halfSize_ = {worldTransform_.scale_.x, worldTransform_.scale_.y, worldTransform_.scale_.z};
    // 接地中なら足元の位置を維持する
	if (isGrounded_) {
		position_.y += halfSize_.y - oldHalfSize.y;
	}

	switch (currentElement_) {
	case ElementType::None:
		objectColor_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});
		break;
	case ElementType::Fire:
		// 火：赤
		objectColor_.SetColor({1.0f, 0.0f, 0.0f, 1.0f});
		break;
	case ElementType::Water:
		// 水：青
		objectColor_.SetColor({0.0f, 0.4f, 1.0f, 1.0f});
		break;
	case ElementType::Stone:
		// 石：灰色
		objectColor_.SetColor({0.5f, 0.5f, 0.5f, 1.0f});
		break;
	case ElementType::Gas:
		// 気体：緑
		objectColor_.SetColor({0.0f, 1.0f, 0.3f, 1.0f});
		break;

	case ElementType::Electric:
		// 電気：黄色
		objectColor_.SetColor({1.0f, 1.0f, 0.0f, 1.0f});
		break;
	}
	worldTransform_.translation_ = position_;
	worldTransform_.matWorld_ = MyMath::MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}