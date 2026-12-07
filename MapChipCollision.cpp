#include "MapChip.h"
#include <cmath>

// Playerと各BlockのAABB衝突を解決する
void MapChip::ResolvePlayerCollision(Player& player) {
	// プレイヤーの現在位置と前フレーム位置
	Vector3 pos = player.GetPosition();
	const Vector3 prevPos = player.GetPreviousPosition();
	const Vector3 playerHalf = player.GetHalfSize();
	const ElementType playerElement = player.GetElement();
	// 接地フラグ
	bool grounded = false;
	// 垂直速度
	float newVerticalVelocity = player.GetVerticalVelocity();
	// 前フレームからのY方向の移動量
	const float moveY = pos.y - prevPos.y;
	// 網目の隙間に合わせた位置補正
	CorrectMeshGapPosition(pos, prevPos, playerHalf);
	// Blockとの衝突判定
	ResolveBlockCollision(pos, prevPos, playerHalf, playerElement, moveY, newVerticalVelocity, grounded);
	// 小ブロックとの衝突判定
	ResolveSmallBlockCollision(pos, prevPos, playerHalf, moveY, newVerticalVelocity, grounded);
	// Doorとの衝突判定
	ResolveDoorCollision(pos, prevPos, playerHalf, newVerticalVelocity, grounded);
	// 砕ける石のトリガー判定
	UpdateBreakableTrigger(pos, playerHalf, playerElement, grounded);
	// 解決後の位置を反映
	player.SetPosition(pos);
	player.SetVerticalVelocity(newVerticalVelocity);
	player.SetGrounded(grounded);
}
// Playerと電気スイッチの当たリ判定
void MapChip::ResolveSwitchCollision(Player& player) {
	// 電気エレメント以外なら何もしない
	if (player.GetElement() != ElementType::Electric) {
		return;
	}
	const Vector3& playerPos = player.GetPosition();
	const Vector3& playerHalf = player.GetHalfSize();
	// 全Switchを調べる
	for (auto& row : switches_) {
		for (auto& sw : row) {

			if (!sw || sw->IsActive()) {
				continue;
			}
			const Vector3& switchPos = sw->GetPosition();
			const Vector3& switchHalf = sw->GetHalfSize();
			// AABBによる接触判定
			bool overlapX = playerPos.x - playerHalf.x < switchPos.x + switchHalf.x && playerPos.x + playerHalf.x > switchPos.x - switchHalf.x;
			bool overlapY = playerPos.y - playerHalf.y < switchPos.y + switchHalf.y && playerPos.y + playerHalf.y > switchPos.y - switchHalf.y;
			bool overlapZ = playerPos.z - playerHalf.z < switchPos.z + switchHalf.z && playerPos.z + playerHalf.z > switchPos.z - switchHalf.z;

			if (overlapX && overlapY && overlapZ) {
				// SwitchをONにする
				sw->Activate();
				// 同じグループIDのDoorを開く
				int groupId = sw->GetGroupId();

				for (auto& doorRow : doors_) {
					for (auto& door : doorRow) {
						if (!door) {
							continue;
						}
						// 同じグループIDのDoorを開く
						if (door->GetGroupId() == groupId) {
							door->Open();
						}
					}
				}
			}
		}
	}
}
// 網目ブロックの位置補正
void MapChip::CorrectMeshGapPosition(Vector3& pos, const Vector3& prevPos, const Vector3& playerHalf) {
	const float gapMoveX = pos.x - prevPos.x;
	const float gapMoveY = pos.y - prevPos.y;
	const float epsilon = 0.0001f;
	// 上下方向に移動していて、横方向には移動していない場合だけ
	if (std::abs(gapMoveX) <= epsilon && std::abs(gapMoveY) > epsilon) {
		// プレイヤーに最も近いマスの中心X座標
		const int candidateColumn = static_cast<int>(std::round(pos.x / blockSize_));
		// 左右にブロックが存在する列だけを対象にする
		if (candidateColumn > 0 && candidateColumn + 1 < static_cast<int>(blocks_[0].size())) {

			const float targetX = static_cast<float>(candidateColumn) * blockSize_;
			// マスの中心から半マス以内にいる場合だけ補正候補にする
			if (std::abs(pos.x - targetX) <= blockSize_ * 0.5f) {
				// 前フレームから現在までのプレイヤーの上下範囲
				const float playerTop = (pos.y > prevPos.y ? pos.y : prevPos.y) + playerHalf.y;
				const float playerBottom = (pos.y < prevPos.y ? pos.y : prevPos.y) - playerHalf.y;

				for (size_t row = 0; row < blocks_.size(); ++row) {
					// 隙間の中央にブロックがないことを確認
					Block* centerBlock = blocks_[row][candidateColumn].get();

					if (centerBlock != nullptr && centerBlock->IsActive() && !centerBlock->IsGoal()) {
						continue;
					}
					// 左右のブロックを取得
					Block* leftBlock = blocks_[row][candidateColumn - 1].get();
					Block* rightBlock = blocks_[row][candidateColumn + 1].get();
					// 左右両方に有効なブロックが必要
					const bool hasLeft = leftBlock != nullptr && leftBlock->IsActive() && !leftBlock->IsGoal();
					const bool hasRight = rightBlock != nullptr && rightBlock->IsActive() && !rightBlock->IsGoal();

					if (!hasLeft || !hasRight) {
						continue;
					}
					// このマスのY座標
					const float cellY = static_cast<float>(blocks_.size() - 1 - row) * blockSize_;
					const float cellHalf = blockSize_ * 0.5f;
					// プレイヤーが上下方向からこのマスに接近しているか
					const bool overlapsVertically = playerTop >= cellY - cellHalf && playerBottom <= cellY + cellHalf;

					if (overlapsVertically) {
						// 補正の強さ
						const float correctionStrength = 0.1f;
						// 隙間の中央へ少しだけ近づける
						pos.x += (targetX - pos.x) * correctionStrength;

						break;
					}
				}
			}
		}
	}
}
// PlayerとブロックのAABB衝突判定
void MapChip::ResolveBlockCollision(Vector3& pos, const Vector3& prevPos, const Vector3& playerHalf, ElementType playerElement, float moveY, float& newVerticalVelocity, bool& grounded) {
	const float epsilon = 0.0001f;
	// 各ブロックとの衝突判定
	for (size_t row = 0; row < blocks_.size(); ++row) {
		for (size_t column = 0; column < blocks_[row].size(); ++column) {

			Block* block = blocks_[row][column].get();

			if (block == nullptr || !block->IsActive()) {
				continue;
			}
			// ゴールは当たり判定を持たない
			if (block->IsGoal()) {
				continue;
			}

			const Vector3 blockPos = block->GetPosition();
			const Vector3 blockHalf = block->GetHalfSize();
			// 現在位置での重なり判定
			const bool overlapX = std::abs(pos.x - blockPos.x) < (playerHalf.x + blockHalf.x);
			const bool overlapY = std::abs(pos.y - blockPos.y) < (playerHalf.y + blockHalf.y);
			const bool overlapZ = std::abs(pos.z - blockPos.z) < (playerHalf.z + blockHalf.z);

			if (!(overlapX && overlapY && overlapZ)) {
				continue;
			}
			// 火エレメントで燃えるブロックに触れた場合
			if (playerElement == ElementType::Fire && block->IsBurnable()) {
				block->Burn();
				continue;
			}
			// 水・気体エレメントなら網目ブロックを通過
			if (playerElement == ElementType::Gas && block->GetType() == BlockType::Mesh) {

				continue;
			}
			// 縦方向の隙間を通過中か確認
			const float moveX = pos.x - prevPos.x;

			if (std::abs(moveY) > epsilon && std::abs(moveX) <= epsilon) {

				const int candidateColumn = static_cast<int>(std::round(pos.x / blockSize_));

				if (candidateColumn > 0 && candidateColumn + 1 < static_cast<int>(blocks_[row].size())) {

					const float targetX = candidateColumn * blockSize_;
					// 隙間の中央付近にいる場合
					if (std::abs(pos.x - targetX) < blockSize_ * 0.5f) {

						Block* centerBlock = blocks_[row][candidateColumn].get();
						Block* leftBlock = blocks_[row][candidateColumn - 1].get();
						Block* rightBlock = blocks_[row][candidateColumn + 1].get();
						// 中央のブロックが空きマスか、ゴールなら左右の衝突を無視
						const bool centerIsEmpty = centerBlock == nullptr || !centerBlock->IsActive() || centerBlock->IsGoal();
						// 左右のブロックが有効か
						const bool leftIsSolid = leftBlock != nullptr && leftBlock->IsActive() && !leftBlock->IsGoal();
						const bool rightIsSolid = rightBlock != nullptr && rightBlock->IsActive() && !rightBlock->IsGoal();
						const bool isSideBlock = static_cast<int>(column) == candidateColumn - 1 || static_cast<int>(column) == candidateColumn + 1;
						// 左右に挟まれた空きマスなら衝突を無視
						if (centerIsEmpty && leftIsSolid && rightIsSolid && isSideBlock) {
							continue;
						}
					}
				}
			}
			// 衝突判定のAABBの上下座標
			const float blockTop = blockPos.y + blockHalf.y;
			const float blockBottom = blockPos.y - blockHalf.y;
			// 前フレームでY方向に重なっていたか
			const bool prevOverlapY = std::abs(prevPos.y - blockPos.y) < (playerHalf.y + blockHalf.y);
			// Y方向の衝突判定
		    bool hitCeiling = moveY > 0.0f && (prevPos.y + playerHalf.y <= blockBottom + epsilon) && (pos.y + playerHalf.y > blockBottom);
			// 上から落下してブロックの上面に着地
		    bool hitFloor = moveY < 0.0f && (prevPos.y - playerHalf.y >= blockTop - epsilon) && (pos.y - playerHalf.y < blockTop);
			// 一方向ブロック: 通過できる向きの上下衝突は無視する
			const bool isOneWay = block->GetType() == BlockType::OneWay;
			const OneWayDirection oneWayDir = block->GetDirection();

			if (isOneWay) {
				if (oneWayDir == OneWayDirection::Up) {
					hitCeiling = false; // 下から上へは通過できる
				}
				if (oneWayDir == OneWayDirection::Down) {
					hitFloor = false; // 上から下へは通過できる
				}
			}
			// 頭打ち
			if (hitCeiling) {
				pos.y = blockBottom - playerHalf.y;
				newVerticalVelocity = 0.0f;
				continue;
			}
			// 着地
			if (hitFloor) {

				pos.y = blockTop + playerHalf.y;
				newVerticalVelocity = 0.0f;
				grounded = true;
				continue;
			}
			// X方向の衝突判定
			if (prevOverlapY) {
				if (isOneWay) {
					// 左右向きの場合だけ、通過できる向きかどうかを判定する
					if (oneWayDir == OneWayDirection::Right || oneWayDir == OneWayDirection::Left) {
						// すでに内部にいる場合は押し戻さない
						const bool prevOverlapX = std::abs(prevPos.x - blockPos.x) < (playerHalf.x + blockHalf.x) - epsilon;
						//どちら側から入ってきたか
						const bool fromLeft = prevPos.x < blockPos.x;

						const bool passable = prevOverlapX || (oneWayDir == OneWayDirection::Right && fromLeft) || (oneWayDir == OneWayDirection::Left && !fromLeft);

						if (passable) {
							continue;
						}
					}
					// 上下向きの場合は、通過できる向きかどうかを判定する
					if (oneWayDir == OneWayDirection::Up || oneWayDir == OneWayDirection::Down) {
						// 通過途中なら押し戻さない
						const bool prevOverlapX = std::abs(prevPos.x - blockPos.x) < (playerHalf.x + blockHalf.x) - epsilon;
						if (prevOverlapX) {
							continue;
						}
					}
				}
				// 重いブロックを石エレメントで押している場合
				if (block->GetType() == BlockType::Heavy && playerElement == ElementType::Stone && std::abs(moveX) > epsilon) {
					// 押す方向
					const float direction = (moveX > 0.0f) ? 1.0f : -1.0f;
					// 重いブロックの移動速度を調整
					const float heavyMoveRate = 0.4f;
					const float heavyMoveX = moveX * heavyMoveRate;
					const float newBlockX = blockPos.x + heavyMoveX;

					bool canMove = true;
					// 移動先に別のブロックがないか確認
					for (size_t checkRow = 0; checkRow < blocks_.size(); ++checkRow) {
						for (size_t checkColumn = 0; checkColumn < blocks_[checkRow].size(); ++checkColumn) {
							Block* otherBlock = blocks_[checkRow][checkColumn].get();

							if (otherBlock == nullptr || !otherBlock->IsActive() || otherBlock == block || otherBlock->IsGoal()) {
								continue;
							}

							const Vector3 otherPos = otherBlock->GetPosition();
							const Vector3 otherHalf = otherBlock->GetHalfSize();
							// 移動先で重なるか確認
							const bool overlapOtherX = std::abs(newBlockX - otherPos.x) < blockHalf.x + otherHalf.x;
							const bool overlapOtherY = std::abs(blockPos.y - otherPos.y) < blockHalf.y + otherHalf.y;
							const bool overlapOtherZ = std::abs(blockPos.z - otherPos.z) < blockHalf.z + otherHalf.z;

							if (overlapOtherX && overlapOtherY && overlapOtherZ) {
								canMove = false;
								break;
							}
						}

						if (!canMove) {
							break;
						}
					}
					// 小ブロックとの衝突判定
					for (size_t checkRow = 0; checkRow < smallBlocks_.size(); ++checkRow) {
						for (size_t checkColumn = 0; checkColumn < smallBlocks_[checkRow].size(); ++checkColumn) {
							for (int quadrant = 0; quadrant < 4; ++quadrant) {

								Block* other = smallBlocks_[checkRow][checkColumn][quadrant].get();

								if (other == nullptr || !other->IsActive()) {
									continue;
								}

								const Vector3 otherPos = other->GetPosition();
								const Vector3 otherHalf = other->GetHalfSize();

								const bool OtoverlapX = std::abs(newBlockX - otherPos.x) < blockHalf.x + otherHalf.x;
								const bool OtoverlapY = std::abs(blockPos.y - otherPos.y) < blockHalf.y + otherHalf.y;
								const bool OtoverlapZ = std::abs(blockPos.z - otherPos.z) < blockHalf.z + otherHalf.z;

								if (OtoverlapX && OtoverlapY && OtoverlapZ) {
									canMove = false;
									break;
								}
							}

							if (!canMove) {
								break;
							}
						}

						if (!canMove) {
							break;
						}
					}
					// ドアとの衝突判定
					if (canMove) {
						for (size_t checkRow = 0; checkRow < doors_.size(); ++checkRow) {
							for (size_t checkColumn = 0; checkColumn < doors_[checkRow].size(); ++checkColumn) {

								Door* door = doors_[checkRow][checkColumn].get();

								if (door == nullptr || door->IsOpen()) {
									continue;
								}

								const Vector3 doorPos = door->GetPosition();
								const Vector3 doorHalf = door->GetHalfSize();

								const bool DoverlapX = std::abs(newBlockX - doorPos.x) < blockHalf.x + doorHalf.x;
								const bool DoverlapY = std::abs(blockPos.y - doorPos.y) < blockHalf.y + doorHalf.y;
								const bool DoverlapZ = std::abs(blockPos.z - doorPos.z) < blockHalf.z + doorHalf.z;

								if (DoverlapX && DoverlapY && DoverlapZ) {
									canMove = false;
									break;
								}
							}

							if (!canMove) {
								break;
							}
						}
					}
					// 移動可能なら重いブロックを動かす
					if (canMove) {

						Vector3 newPosition = blockPos;
						newPosition.x = newBlockX;

						block->SetPosition(newPosition);
						// 重いブロックが移動した
						hasMovedHeavyBlock_ = true;
						// プレイヤーもブロックに接した位置に調整
						if (direction > 0.0f) {
							pos.x = newBlockX - blockHalf.x - playerHalf.x;
						} else {
							pos.x = newBlockX + blockHalf.x + playerHalf.x;
						}

						continue;
					}
				}
				// 押せない場合、または通常ブロックの場合は押し戻す
				if (pos.x > blockPos.x) {
					pos.x = blockPos.x + blockHalf.x + playerHalf.x;
				} else {
					pos.x = blockPos.x - blockHalf.x - playerHalf.x;
				}
			}
		}
	}
}
// Playerと小ブロックのAABB衝突判定
void MapChip::ResolveSmallBlockCollision(Vector3& pos, const Vector3& prevPos, const Vector3& playerHalf, float moveY, float& newVerticalVelocity, bool& grounded) {

	const float epsilon = 0.0001f;

	for (size_t row = 0; row < smallBlocks_.size(); ++row) {
		for (size_t column = 0; column < smallBlocks_[row].size(); ++column) {
			for (int quadrant = 0; quadrant < 4; ++quadrant) {

				Block* block = smallBlocks_[row][column][quadrant].get();

				if (block == nullptr || !block->IsActive()) {
					continue;
				}

				const Vector3 blockPos = block->GetPosition();
				const Vector3 blockHalf = block->GetHalfSize();
				// 現在位置での重なり判定
				const bool overlapX = std::abs(pos.x - blockPos.x) < (playerHalf.x + blockHalf.x);
				const bool overlapY = std::abs(pos.y - blockPos.y) < (playerHalf.y + blockHalf.y);
				const bool overlapZ = std::abs(pos.z - blockPos.z) < (playerHalf.z + blockHalf.z);

				if (!(overlapX && overlapY && overlapZ)) {
					continue;
				}

				const float blockTop = blockPos.y + blockHalf.y;
				const float blockBottom = blockPos.y - blockHalf.y;
				// 上から落下してきたか
				const bool hitFloor = moveY < 0.0f && (prevPos.y - playerHalf.y >= blockTop - epsilon) && (pos.y - playerHalf.y < blockTop);
				// 下から上昇してきたか
				const bool hitCeiling = moveY > 0.0f && (prevPos.y + playerHalf.y <= blockBottom + epsilon) && (pos.y + playerHalf.y > blockBottom);
				// 着地
				if (hitFloor) {
					pos.y = blockTop + playerHalf.y;
					newVerticalVelocity = 0.0f;
					grounded = true;
					continue;
				}
				// 頭打ち
				if (hitCeiling) {
					pos.y = blockBottom - playerHalf.y;
					newVerticalVelocity = 0.0f;
					continue;
				}
				// 横方向の押し戻し
				const bool prevOverlapY = std::abs(prevPos.y - blockPos.y) < (playerHalf.y + blockHalf.y);

				if (prevOverlapY) {
					if (pos.x > blockPos.x) {
						pos.x = blockPos.x + blockHalf.x + playerHalf.x;
					} else {
						pos.x = blockPos.x - blockHalf.x - playerHalf.x;
					}
				}
			}
		}
	}
}
// PlayerとドアのAABB衝突判定
void MapChip::ResolveDoorCollision(Vector3& pos, const Vector3& prevPos, const Vector3& playerHalf, float& newVerticalVelocity, bool& grounded) {
	const float epsilon = 0.0001f;
	// Doorとの衝突判定
	for (size_t row = 0; row < doors_.size(); ++row) {
		for (size_t column = 0; column < doors_[row].size(); ++column) {

			Door* door = doors_[row][column].get();
			// Doorが存在しない、または開いている場合は無視
			if (door == nullptr || door->IsOpen()) {
				continue;
			}

			const Vector3 doorPos = door->GetPosition();
			const Vector3 doorHalf = door->GetHalfSize();
			// 現在位置での重なり判定
			const bool overlapX = std::abs(pos.x - doorPos.x) < (playerHalf.x + doorHalf.x);
			const bool overlapY = std::abs(pos.y - doorPos.y) < (playerHalf.y + doorHalf.y);
			const bool overlapZ = std::abs(pos.z - doorPos.z) < (playerHalf.z + doorHalf.z);

			if (!(overlapX && overlapY && overlapZ)) {
				continue;
			}
			// Doorの上下座標
			const float doorTop = doorPos.y + doorHalf.y;
			const float doorBottom = doorPos.y - doorHalf.y;
			// 前フレームでY方向に重なっていたか
			const bool prevOverlapY = std::abs(prevPos.y - doorPos.y) < (playerHalf.y + doorHalf.y);
			// 前フレームからのY方向の移動量
			const float doorMoveY = pos.y - prevPos.y;
			// 上方向への衝突（頭打ち）
			const bool hitCeiling = doorMoveY > 0.0f && (prevPos.y + playerHalf.y <= doorBottom + epsilon) && (pos.y + playerHalf.y > doorBottom);
			// 下方向への衝突（着地）
			const bool hitFloor = doorMoveY < 0.0f && (prevPos.y - playerHalf.y >= doorTop - epsilon) && (pos.y - playerHalf.y < doorTop);
			// 頭打ち
			if (hitCeiling) {
				pos.y = doorBottom - playerHalf.y;
				newVerticalVelocity = 0.0f;
				continue;
			}
			// 着地
			if (hitFloor) {
				pos.y = doorTop + playerHalf.y;
				newVerticalVelocity = 0.0f;
				grounded = true;
				continue;
			}
			// X方向・Z方向の衝突判定
			if (prevOverlapY) {
				// X軸で押し戻す
				if (pos.x > doorPos.x) {
					pos.x = doorPos.x + doorHalf.x + playerHalf.x;
				} else {
					pos.x = doorPos.x - doorHalf.x - playerHalf.x;
				}
			}
		}
	}
}
// プレイヤーが終点に到達したか
bool MapChip::HasPlayerReachedGoal(const Player& player) const {

	const Vector3 pos = player.GetPosition();
	const Vector3 playerHalf = player.GetHalfSize();

	for (size_t row = 0; row < blocks_.size(); ++row) {
		for (size_t column = 0; column < blocks_[row].size(); ++column) {

			const Block* block = blocks_[row][column].get();

			if (block == nullptr || !block->IsGoal()) {
				continue;
			}

			const Vector3 blockPos = block->GetPosition();
			const Vector3 blockHalf = block->GetHalfSize();
			// AABBによる重なり判定
			const bool overlapX = std::abs(pos.x - blockPos.x) < (playerHalf.x + blockHalf.x);
			const bool overlapY = std::abs(pos.y - blockPos.y) < (playerHalf.y + blockHalf.y);
			const bool overlapZ = std::abs(pos.z - blockPos.z) < (playerHalf.z + blockHalf.z);

			if (overlapX && overlapY && overlapZ) {
				return true;
			}
		}
	}

	return false;
}
// 火のギミックとの接触判定
bool MapChip::ResolveFireCollision(Player& player) {
	// プレイヤーの情報を取得
	const Vector3& playerPos = player.GetPosition();
	const Vector3& playerHalf = player.GetHalfSize();
	ElementType playerElement = player.GetElement();
	// マップ上の火をすべて調べる
	for (auto& row : fires_) {
		for (auto& fire : row) {
			// 火が存在しない、消えている場合は無視
			if (!fire || fire->IsExtinguished()) {
				continue;
			}

			const Vector3& firePos = fire->GetPosition();
			const Vector3& fireHalf = fire->GetHalfSize();
			// AABBによる接触判定
			bool overlapX = std::abs(playerPos.x - firePos.x) < (playerHalf.x + fireHalf.x);
			bool overlapY = std::abs(playerPos.y - firePos.y) < (playerHalf.y + fireHalf.y);
			bool overlapZ = std::abs(playerPos.z - firePos.z) < (playerHalf.z + fireHalf.z);
			// 接触していなければ次の火を調べる
			if (!overlapX || !overlapY || !overlapZ) {
				continue;
			}
			// 水なら火を消す
			if (playerElement == ElementType::Water) {
				fire->Extinguish();
				continue;
			}
			// 水以外なら火に触れたことを通知
			return true;
		}
	}

	return false;
}