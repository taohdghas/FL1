#pragma once
#include "Scene.h"
#include "SceneType.h"
#include <memory>

class SceneManager {
public:
	void Initialize();
	void Finalize();
	void Update();
	void Draw();

	// シーンを変更
	void ChangeScene(SceneType sceneType);

private:
	// シーンを生成する関数
	std::unique_ptr<Scene> CreateScene(SceneType sceneType);

private:
	std::unique_ptr<Scene> currentScene_;
	SceneType nextScene_ = SceneType::Title;
	bool isSceneChangeRequested_ = false;
};