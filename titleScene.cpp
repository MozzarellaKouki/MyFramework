#include "main.h"
#include "keyboard.h"
#include "titleScene.h"
#include "gameScene.h"
#include "gameObjectManager.h"
#include "textureManager.h"
#include "camera.h"
#include "renderer.h"	
#include "player3D.h"
#include "explosion.h"

#include "titlefield.h"



#include <vector>

void TitleScene::Init()
{

	//カメラの初期化
	m_Camera = m_World.CreateCamera(); //持ち主は World。シーンは借りて使うだけ


	auto* field3 =
		m_World.Create<Field3>();

	m_Camera->GetTransform()->SetPosition({0, 600, -10});
	m_Camera->SetView({ 0,-90,0 });




}


void TitleScene::Uninit()
{


}

void TitleScene::Update()
{

	m_World.Update(1.0f / 60.0f);

	//デバッグ用
	if (Keyboard_IsKeyDownTrigger(KK_ENTER) || Keyboard_IsKeyDownTrigger(KK_SPACE))
	{
		SceneManager::ChangeScene(std::make_unique<GameScene>());
	}
}

void TitleScene::Draw()
{

	m_World.ApplyCamera(); //オブジェクトを描く前に呼ぶ（3D のプロジェクションもカメラが設定する）

	m_World.Draw();
}
