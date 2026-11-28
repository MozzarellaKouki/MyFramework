#include "main.h"
#include "keyboard.h"
#include "resultScene.h"
#include "titleScene.h"
#include "gameObjectManager.h"
#include "textureManager.h"
#include "camera.h"
#include "renderer.h"	
#include "player3D.h"
#include "explosion.h"


#include "resultfield.h"



#include <vector>

void ResultScene::Init()
{

	//カメラの初期化
	m_Camera = m_World.CreateCamera(); //持ち主は World。シーンは借りて使うだけ

	auto* field2 =
		m_World.Create<Field2>();

	m_Camera->GetTransform()->SetPosition({ 0, 600, -10 });
	m_Camera->SetView({ 0,-90,0 });


}


void ResultScene::Uninit()
{


}

void ResultScene::Update()
{

	m_World.Update(1.0f / 60.0f);

	
	if (Keyboard_IsKeyDownTrigger(KK_ENTER) || Keyboard_IsKeyDownTrigger(KK_SPACE))
	{
		SceneManager::ChangeScene(std::make_unique<TitleScene>());
	}


}

void ResultScene::Draw()
{

	m_World.ApplyCamera(); //オブジェクトを描く前に呼ぶ（3D のプロジェクションもカメラが設定する）

	m_World.Draw();
}
