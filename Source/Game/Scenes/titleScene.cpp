#include "Engine/Core/main.h"
#include "Engine/Input/keyboard.h"
#include "Game/Scenes/titleScene.h"
#include "Game/Scenes/gameScene.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Graphics/texture.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Object/transform.h"
#include "Game/Systems/gameObjectFactory.h"
#include "Engine/Animation/easing.h"
#include "Engine/Debug/debugUI.h"
#include "imgui.h"


#include <cmath>
#include <iterator>


namespace
{
	//--- 導入のカメラ ---------------------------------------------
	// フィールド（約 100x100、中心が原点）の奥から回り込んで、手前の終点に降りてくる
	struct CameraKey { Vector3 Position; Vector3 Target; };
	const CameraKey IntroKeys[] =
	{
		{ { 110.0f, 60.0f,  90.0f }, { 0.0f, 0.0f, 0.0f } },   //奥の高いところから
		{ { 125.0f, 40.0f, -30.0f }, { 0.0f, 4.0f, 0.0f } },   //右に回り込み
		{ {  55.0f, 24.0f, -90.0f }, { 0.0f, 6.0f, 0.0f } },   //手前へ
		{ {   0.0f, 14.0f, -55.0f }, { 0.0f, 6.0f, 0.0f } },   //終点（この後の待機もここ）
	};
	const Vector3 IntroEndPosition = IntroKeys[std::size(IntroKeys) - 1].Position;
	const Vector3 IntroEndTarget = IntroKeys[std::size(IntroKeys) - 1].Target;

	constexpr float IntroDuration = 8.0f;
	constexpr float LogoDuration = 3.0f;
	constexpr float IdleDuration = 20.0f;   //操作がなければ、この後に最初へ戻る

	constexpr float LogoMaxAlpha = 0.9f;    //仮ロゴは画面全体を覆うので、背景が少し透けるように
  
}


void TitleScene::Init()
{
	m_Camera = m_World.CreateCamera();
	for (const CameraKey& key : IntroKeys)
		m_IntroPath.AddPoint(key.Position, key.Target);
	m_IntroPath.Apply(*m_Camera, 0.0f);

	m_Skyplate.Init();
	m_Skyplate.SetCamera(m_Camera);

	GameObjectFactory::CreateField(m_World);

	m_Logo.Init();
	m_Logo.SetTexture(ResourceManager::Load<Texture>(L"Asset/texture/Title.png"));
	m_Logo.SetPivot(0.5f, 0.5f);
	m_Logo.SetPosition(static_cast<float>(Engine::GetScreenWidth() / 2), static_cast<float>(Engine::GetScreenHeight() / 2));
	m_Logo.SetSize(static_cast<float>(Engine::GetScreenWidth()), static_cast<float>(Engine::GetScreenHeight()));
	m_Logo.SetAlpha(0.0f);
	m_Logo.SetScale(1.0f, 1.0f);

	BuildTimeline();
}




void TitleScene::BuildTimeline()
{
	//導入: カメラが世界の上を飛んで、終点に近づく
	m_Timeline.Add("導入", IntroDuration, [this](float t)
	{
		m_IntroPath.Apply(*m_Camera, Easing::InOutCubic(t));
	});

	//ロゴ: フェードで出てくる（後でバネで弾ませる）
	//導入を飛ばして来ることもあるので、カメラはこの区間が自分で置く
	m_Timeline.Add("ロゴ", LogoDuration, [this](float t)
	{
		UpdateIdleCamera();
		m_Logo.SetAlpha(LogoMaxAlpha * Easing::OutCubic(t));
	},
		[this]
		{
			m_LogoScaleSpringX.SetCurrent(0.0f);
			m_LogoScaleSpringX.SetTarget(1.0f);
			m_LogoScaleSpringX.SetVelocity(0.0f);
			m_LogoScaleSpringX.SetDamping(2.0f);
							   
			m_LogoScaleSpringY.SetCurrent(0.0f);
			m_LogoScaleSpringY.SetTarget(1.0f);
			m_LogoScaleSpringY.SetVelocity(0.0f);
			m_LogoScaleSpringY.SetDamping(4.0f);
		});

	//待機: 背景は動き続ける
	m_Timeline.Add("待機", IdleDuration, [this](float t)
	{
		UpdateIdleCamera();
		m_Logo.SetAlpha(LogoMaxAlpha);
	});

	//最初に戻る: シーンごと作り直す（状態のリセット漏れが起きない）
	m_Timeline.OnFinished([this]
	{
		m_Leaving = true;
		SceneManager::ChangeScene(std::make_unique<TitleScene>());
	});
}


void TitleScene::SetCamera(const Vector3& position, const Vector3& target)
{
	m_Camera->GetTransform()->SetPosition(position);
	m_Camera->SetView(target);
}


void TitleScene::UpdateIdleCamera()
{
	//終点の周りを、ゆっくり左右に揺れる（止まった絵にしない）
	//揺れの時間は待機に入ってから数える（0 から始まるので、導入の終点から跳ばない）
	m_IdleTime += 1.0f / 60.0f;
	const float sway = std::sin(m_IdleTime * 0.3f) * 12.0f;
	const float bob = std::sin(m_IdleTime * 0.5f) * 2.0f;
	SetCamera(IntroEndPosition + Vector3(sway, bob, 0.0f), IntroEndTarget);
}


void TitleScene::Uninit()
{
	m_Logo.Uninit();
	m_Skyplate.Uninit();
}


void TitleScene::Update()
{
	if (m_Leaving)
		return;

	constexpr float dt = 1.0f / 60.0f;

	//台本 → World の順（台本が動かしたカメラを、同じフレームで World が反映する）
	m_Timeline.Update(dt);
	if (m_Leaving)
		return;

	m_World.Update(dt);

	m_Skyplate.SetCamera(m_World.GetActiveCamera());
	m_Skyplate.Update(dt);

	if (Keyboard_IsKeyDownTrigger(KK_ENTER) || Keyboard_IsKeyDownTrigger(KK_SPACE))
	{
		const Timeline::Section* section = m_Timeline.GetCurrentSection();

		if (section != nullptr && section->Name == "導入")
		{
			m_Timeline.SkipTo("ロゴ");
		}
		else
		{
			m_Leaving = true;
			SceneManager::ChangeScene(std::make_unique<GameScene>());
		}
	}

	m_Logo.SetScale(m_LogoScaleSpringX.Update(dt), m_LogoScaleSpringY.Update(dt));
}


void TitleScene::Draw()
{
	m_World.ApplyCamera();

	m_Skyplate.Draw();
	m_World.Draw();

	Renderer::Set2D();
	m_Logo.Draw();
}


void TitleScene::DrawDebugUI()
{
	ImGui::SetNextWindowSize(ImVec2(380.0f, 0.0f), ImGuiCond_FirstUseEver);   //最初だけこの幅（高さは中身に合わせる）
	ImGui::Begin(U8("タイトル"));

	//台本の今の位置。バーを動かすと、その時刻へ飛ぶ
	const Timeline::Section* current = m_Timeline.GetCurrentSection();
	ImGui::Text(U8("区間: %s"), current ? DebugUI::ToUTF8(current->Name).c_str() : "-");

	float time = m_Timeline.GetTime();
	if (ImGui::SliderFloat(U8("時刻（秒）"), &time, 0.0f, m_Timeline.GetTotalDuration(), "%.2f"))
		m_Timeline.Seek(time);

	//区間の先頭へ飛ぶボタン
	for (const Timeline::Section& section : m_Timeline.GetSections())
	{
		if (ImGui::Button(DebugUI::ToUTF8(section.Name).c_str()))
			m_Timeline.SkipTo(section.Name);
		ImGui::SameLine();
	}
	ImGui::NewLine();

	ImGui::End();
}
