#include "Engine/Core/main.h"
#include "Engine/Input/keyboard.h"
#include "Game/Scenes/gameScene.h"
#include "Game/Scenes/resultScene.h"
#include "Engine/Object/gameObjectManager.h"
#include "Engine/Resource/textureManager.h"
#include "Game/Objects/field.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Graphics/renderer.h"	
#include "Game/Objects/player3D.h"
#include "Game/Objects/explosion.h"
#include "Engine/Audio/audio.h"
#include "Engine/Components/audioComponent.h"
#include "Game/Systems/scoreManager.h"
#include "Game/Systems/gameObjectFactory.h"
#include "Engine/Audio/audioManager.h"

#include "Engine/Collision/boxColliderComponent.h"
#include "Engine/Core/debugCommands.h"







#include <vector>


void GameScene::Init()
{

	//カメラの初期化
	m_Camera = m_World.CreateCamera(); //持ち主は World。シーンは借りて使うだけ

	m_Skyplate.Init();
	m_Skyplate.SetCamera(m_Camera);

	m_NumberRenderer.Init();
	ScoreManager::Init(1);



	m_Player = GameObjectFactory::CreatePlayer(m_World);
	auto* field = GameObjectFactory::CreateField(m_World);
	auto* scoreObjectSpawner = GameObjectFactory::CreateScoreObjectSpawner(m_World, m_Player);

	//GameObjectFactory::CreateBGM(m_World);
	AudioManager::PlayBGM
	(
		0,
		"Asset/Sound/BGM_clock.wav"
	);

	m_Camera->SetTarget(m_Player);




	RegisterDebugCommands();
}

void GameScene::RegisterDebugCommands()
{
	DebugCommands::AddTrigger(KK_B, "リザルトへ遷移", []
	{
		SceneManager::ChangeScene(std::make_unique<ResultScene>());
	});

	DebugCommands::AddTrigger(KK_V, "敵を生成", [this]
	{
		GameObjectFactory::CreateEnemy(m_World, m_Player);
	});
}


void GameScene::Uninit()
{
	m_Skyplate.Uninit();


	AudioManager::StopBGM();
	
}

void GameScene::Update()
{
	
	m_World.Update(1.0f / 60.0f);

	//空はアクティブなカメラの正面に置く（カメラを切り替えても空が付いてくるように）
	m_Skyplate.SetCamera(m_World.GetActiveCamera());
	m_Skyplate.Update(1.0f / 60.0f);


	int score = ScoreManager::GetScore(0);

	if (m_NextEnemyScore <= 20000 && score >= m_NextEnemyScore)
	{
		GameObjectFactory::CreateEnemy(m_World, m_Player);

		m_NextEnemyScore += 2000;
		if (m_NextEnemyScore >= 22000 && m_NextEnemyScore <= 24000) AudioManager::PlaySE(SEType::Enemy);
	}

	if (ScoreManager::GetScore(0) >= 30000)
	{
		SceneManager::ChangeSceneWhite(std::make_unique<ResultScene>());
		return;
	}


	// プレイヤーの位置を音のリスナー位置に設定
	auto* transform = m_Player->GetTransform();
	if (transform != nullptr)
	{
		Vector3 pos = transform->GetPosition();

		if (pos.x < -1000.0f ||
			pos.x >  1000.0f ||
			pos.z < -1000.0f ||
			pos.z >  1000.0f)
		{
			SceneManager::QuitWithFade(0.06f);
			return;
		}

		AudioManager::SetListenerPosition(pos);
	}
}

void GameScene::Draw()
{

	m_World.ApplyCamera(); //オブジェクトを描く前に呼ぶ（3D のプロジェクションもカメラが設定する）

	m_Skyplate.Draw();
	m_World.Draw();

	Renderer::Set2D(); //2D描写
	m_NumberRenderer.Draw(ScoreManager::GetScore(0), 20, 20);
}
