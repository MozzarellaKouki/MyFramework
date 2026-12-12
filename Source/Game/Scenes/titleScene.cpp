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
#include "Game/Objects/water.h"
#include "Game/Objects/waterfall.h"
#include "Game/Objects/waterBalls.h"
#include "Game/Objects/islandUnderside.h"
#include "Game/Objects/field.h"
#include "Game/Effects/particleTemperSettings.h"
#include "Engine/Components/particleEmitterComponent.h"
#include "Engine/Object/spatialObject.h"
#include "Engine/Components/meshRendererComponent.h"
#include "Engine/Core/debugCommands.h"
#include "Engine/Terrain/heightFieldData.h"
#include "Engine/Animation/easing.h"
#include "Engine/Debug/debugUI.h"
#include "imgui.h"


#include <algorithm>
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

	//--- ゲームスタート（退場）の演出 --------------------------------
	// ロゴは「小さく跳ねてから、重力でストンと落ちる」。画面の y は下向きがプラス。
	//   y(t) = y0 + v0·t + ½·g·t²     （v0 はマイナス = 上向きの初速）
	//   跳ねの頂点: 速さ v0 + g·t = 0 → t = -v0 / g,  その時の高さ = v0² / (2g)
	// 画面の高さ H に対する割合で決める（画面の大きさが変わっても同じ動きに見えるように）
	//   跳ねの頂点まで 0.1 秒・跳ねる高さ 0.035H にしたい
	//   高さ = v0²/(2g) と t = -v0/g から  v0 = -2·高さ / t = -0.7H,  g = -v0 / t = 7H
	//   画面の外（約 1.05H 下）まで: 1.05H = -0.7H·t + 3.5H·t² → t ≈ 0.66 秒
	constexpr float ExitHopSpeed = -0.7f;      //× H（1秒あたり）
	constexpr float ExitGravity = 7.0f;        //× H（1秒あたり、毎秒）
	constexpr float ExitDuration = 1.6f;       //押してから次の画面へ行くまで（水の玉が着水しきるのを待つ）

	//ロゴが止まる定位置（画面の上から 1/4）。降りてくる演出と、落とす演出の両方で使う
	float LogoRestY() { return static_cast<float>(Engine::GetScreenHeight() / 4); }

	constexpr float IntroDuration = 8.0f;
	constexpr float LogoAppearDuration = 1.0f;
	constexpr float LogoDuration = 3.0f;
	constexpr float IdleDuration = 20.0f;   //操作がなければ、この後に最初へ戻る


	//--- 水面 ------------------------------------------------------
	// フィールドの中央のくぼみ（深さ約 8）に水がたまり、丘だけが顔を出す高さ
	const Vector3 FieldCenter = { 0.0f, 0.0f, 5.0f };      //フィールド（field.cpp）の中心
	const Vector3 WaterPosition = { 0.0f, -1.5f, 5.0f };   //フィールドと同じ中心（z = 5）
	const Vector3 LakeCenter = { 2.5f, 0.0f, 7.5f };       //くぼみの真ん中。ロゴが出る時、ここから波紋が広がる

	constexpr bool EnableWaterfall = false;   //地面の端からこぼれる水（D）。丸い島に合わせるまでオフ
}


void TitleScene::Init()
{
	m_Camera = m_World.CreateCamera();
	for (const CameraKey& key : IntroKeys)
		m_IntroPath.AddPoint(key.Position, key.Target);
	m_IntroPath.Apply(*m_Camera, 0.0f);

	m_Skyplate.Init();
	m_Skyplate.SetCamera(m_Camera);

	//地面はマス目を細かくする（粗いと、水との境目＝岸辺がギザギザになる）
	HeightFieldConfig fieldConfig;
	fieldConfig.segmentsX = 128;
	fieldConfig.segmentsZ = 128;
	fieldConfig.circular = true;   //丸い島にする（タイトルは歩かないので、当たり判定が四角のままでも困らない。今後処理まとめる）
	Field* field = GameObjectFactory::CreateField(m_World, fieldConfig);

	//地面の縁から下へ岩を垂らして、空に浮かぶ島にする（地面の位置・大きさに自動で合わせる）
	IslandUnderside* underside = m_World.Create<IslandUnderside>(field);

	//夜明けで色を変える地面（元の色を覚えておき、夜の色を掛ける）
	AddGroundTint(field->GetComponent<MeshRendererComponent>());
	AddGroundTint(underside->GetComponent<MeshRendererComponent>());

	//水は地面の後に作る（地面の上に半透明で重ねて描くため）
	//地面（直径 100 の円）より少し小さい円にして、浮いている地面の端から水がはみ出さないようにする
	Water::Config waterConfig;
	waterConfig.Width = 90.0f;
	waterConfig.Depth = 90.0f;
	waterConfig.Circular = true;
	m_Water = m_World.Create<Water>(waterConfig);
	m_Water->GetTransform()->SetPosition(WaterPosition);

	//水面の各頂点の真下の地面の高さを覚えさせる（岸辺の浅い所で波を弱め、地面にめり込まないように）
	m_Water->BakeGroundHeights([field](float x, float z, float& outY)
	{
		return field->TryGetWorldHeight(x, z, outY);
	});

	//湖から浮かび上がる水の玉（水の後に作る。水面より下の部分は、水面で隠れる）
	m_WaterBalls = m_World.Create<WaterBalls>(m_Water);
	m_WaterBalls->GetTransform()->SetPosition(LakeCenter);

	//島の上を漂う蛍の光
	{
		SpatialObject* fireflies = m_World.Create<SpatialObject>();
		fireflies->GetTransform()->SetPosition(FieldCenter);
		m_Fireflies = fireflies->AddComponent<ParticleEmitterComponent>();
		m_Fireflies->Configure(ParticleTemperSettings::Fireflies());
		m_Fireflies->SetBillboardType(BillboardType::Full);
		m_Fireflies->Play();

		//見えないところで時間を進めて、最初から蛍が出そろっているようにする（ループで作り直しても同じ）
		constexpr float step = 1.0f / 30.0f;
		for (float t = 0.0f; t < 10.0f; t += step)
			m_Fireflies->Update(step);
	}

	//地面の4辺からこぼれ落ちて、空へ昇っていく水
	//今はオフ: 粒が「まっすぐな4辺」から出るので、丸い島に合わない（円周から出せるようにしたら戻す）
	if constexpr (EnableWaterfall)
	{
		m_Waterfall = m_World.Create<Waterfall>();
		m_Waterfall->GetTransform()->SetPosition(FieldCenter);
		m_Waterfall->Prewarm(8.0f);   //ループで作り直しても、最初から粒が出そろっているように
	}

	//デバッグ: ロゴを隠して背景（水面など）を確認する
	DebugCommands::AddTrigger(KK_H, "ロゴの表示を切り替え", [this] { m_ShowLogo = !m_ShowLogo; });

	m_Logo.Init();
	m_Logo.SetTexture(ResourceManager::Load<Texture>(L"Asset/texture/Title.png"));
	m_Logo.SetPivot(0.5f, 0.5f);
	m_Logo.SetPosition(static_cast<float>(Engine::GetScreenWidth() / 2), static_cast<float>(Engine::GetScreenHeight() * 1.5f));
	m_Logo.SetSizeFromTexture(0.4f);
	m_Logo.SetAlpha(0.0f);
	m_Logo.SetScale(1.0f, 1.0f);

	//夜から始める。バネは少しやわらかめ（行き過ぎて、一瞬まぶしく光ってから落ち着く）
	//  ω = √硬さ = √30 ≈ 5.5,  減衰比 ζ = ブレーキ / (2ω) = 6 / 11 ≈ 0.55
	//  ζ < 1 なので行き過ぎる。行き過ぎは約 exp(-πζ/√(1-ζ²)) ≈ exp(-2.06) ≈ 13%（1.13 まで）
	m_DaySpring.SetCurrent(0.0f);
	m_DaySpring.SetTarget(0.0f);
	m_DaySpring.SetVelocity(0.0f);
	m_DaySpring.SetStiffness(30.0f);
	m_DaySpring.SetDamping(40.0f);
	m_Day = 0.0f;
	ApplyDayNight(m_Day);

	BuildTimeline();
}


//--------------------------------------------------------------
// ゲームスタート: ロゴがストンと落ち、水の玉も湖へ落ちてから、次の画面へ
//--------------------------------------------------------------
void TitleScene::StartExit()
{
	m_Exiting = true;
	m_ExitRequested = false;

	//ロゴは定位置から落とす（降りてくる途中で押された時は、着くまで待ってからここに来る）
	//最後のフレームで t がぴったり 1 にならず少し手前で止まることもあるので、定位置に置き直す
	m_ExitStartY = LogoRestY();
	m_Logo.SetPosition(m_Logo.GetPositionX(), m_ExitStartY);
	m_Logo.SetAlpha(1.0f);

	//着いた瞬間の「つぶれて弾む」演出（ロゴ区間に入った時に始まる）は取り消して、元の大きさから落とす
	m_LogoScaleSpringX.SetCurrent(1.0f);
	m_LogoScaleSpringX.SetTarget(1.0f);
	m_LogoScaleSpringX.SetVelocity(0.0f);
	m_LogoScaleSpringY.SetCurrent(1.0f);
	m_LogoScaleSpringY.SetTarget(1.0f);
	m_LogoScaleSpringY.SetVelocity(0.0f);

	//まだ夜のうちに押されても、朝にする
	m_DaySpring.SetTarget(1.0f);

	//ロゴと同時に、水の玉も落とす
	if (m_WaterBalls)
		m_WaterBalls->DropAll();

	m_ExitTimeline.Add("退場", ExitDuration, [this](float t)
	{
		//ふだんの台本を止めているので、カメラの漂いはここで続ける
		UpdateIdleCamera();

		//経過時間（秒）。t は区間の中の 0〜1 なので、長さを掛けて戻す
		const float seconds = t * ExitDuration;
		const float h = static_cast<float>(Engine::GetScreenHeight());
		const float v0 = ExitHopSpeed * h;
		const float g = ExitGravity * h;

		//y(t) = y0 + v0·t + ½·g·t²
		const float y = m_ExitStartY + v0 * seconds + 0.5f * g * seconds * seconds;
		m_Logo.SetPosition(m_Logo.GetPositionX(), y);
	});

	//今はタイトルしかないので、次の画面もタイトル（ゲームができたら GameScene に差し替える）
	//暗くなっていく間も、波・蛍・カメラは動き続ける（KeepUpdating）
	m_ExitTimeline.OnFinished([this]
	{
		m_Leaving = true;
		SceneManager::ChangeScene(std::make_unique<TitleScene>(), FadeUpdate::KeepUpdating);
	});
}


void TitleScene::AddGroundTint(MeshRendererComponent* renderer)
{
	if (!renderer)
		return;

	TintTarget target;
	target.Renderer = renderer;
	target.BaseColor = renderer->GetMaterial().color;
	m_GroundTints.push_back(target);
}


//--------------------------------------------------------------
// 昼の明るさ day（0 = 夜, 1 = 朝）を、空・地面・蛍に反映する
//
//   掛ける色 = Lerp(夜の色, 白, day) = 夜の色 + (1 - 夜の色) · day
//   day が 1 を少し超えると（バネの行き過ぎ）、掛ける色が 1 を超える。
//   → 画像がいつもより明るくなり、朝日が差した瞬間の「まぶしさ」になる
//   蛍の明るさ = 1 - day（朝になるほど消える。0 未満にはしない）
//--------------------------------------------------------------
void TitleScene::ApplyDayNight(float day) //引っ越し予定
{
	auto tint = [day](const Color& night)
	{
		return DirectX::XMFLOAT4(
			Lerp(night.r, 1.0f, day),
			Lerp(night.g, 1.0f, day),
			Lerp(night.b, 1.0f, day),
			1.0f);
	};

	m_Skyplate.SetColor(tint(m_DayNight.NightSky));

	const DirectX::XMFLOAT4 ground = tint(m_DayNight.NightGround);
	for (TintTarget& target : m_GroundTints)
	{
		target.Renderer->GetMaterial().color = DirectX::XMFLOAT4(
			target.BaseColor.x * ground.x,
			target.BaseColor.y * ground.y,
			target.BaseColor.z * ground.z,
			target.BaseColor.w);
	}

	if (m_Fireflies)
		m_Fireflies->SetBrightness(std::clamp(1.0f - day, 0.0f, 1.0f));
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
	m_Timeline.Add("ロゴ出現", LogoAppearDuration, [this](float t)
		{
			UpdateIdleCamera();
			m_Logo.SetPosition(m_Logo.GetPositionX(), Easing::OutCubic(t));

			const float endY = LogoRestY();   //最後に止まる位置

			const float y = Lerp(static_cast<float>(Engine::GetScreenHeight() * -0.5f), endY, Easing::InCubic(t));
			m_Logo.SetPosition(m_Logo.GetPositionX(), y);
		},
		[this]
		{
			m_Logo.SetAlpha(1.0f);
		});

	m_Timeline.Add("ロゴ", LogoDuration, [this](float t)
	{
		UpdateIdleCamera();
		
	},
		[this]
		{

			m_LogoScaleSpringY.SetCurrent(0.0f);
			m_LogoScaleSpringY.SetTarget(1.0f);
			m_LogoScaleSpringY.SetVelocity(0.0f);
			m_LogoScaleSpringY.SetDamping(4.0f);

			//ロゴが弾むのと同時に、湖の真ん中から波紋が広がる
			m_Water->StartRipple(LakeCenter.x, LakeCenter.z);

			//夜明けのバネを動かす
			m_DaySpring.SetTarget(1.0f);
		});

	//待機: 背景は動き続ける
	m_Timeline.Add("待機", IdleDuration, [this](float t)
	{
		UpdateIdleCamera();
		m_Logo.SetAlpha(1.0f);
	});

	//最初に戻る: シーンごと作り直す（状態のリセット漏れが起きない）
	m_Timeline.OnFinished([this]
	{
		m_Leaving = true;
		SceneManager::ChangeScene(std::make_unique<TitleScene>(), FadeUpdate::KeepUpdating);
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
	constexpr float dt = 1.0f / 60.0f;

	//台本 → World の順（台本が動かしたカメラを、同じフレームで World が反映する）
	//  ・切り替えを頼んだ後（暗くなっていく間）: 台本はもう終わっているので、カメラの漂いだけ続ける
	//  ・退場の演出中: ふだんの台本を止めて、退場の台本だけを進める（ロゴの位置の取り合いを防ぐ）
	if (m_Leaving)
		UpdateIdleCamera();
	else if (m_Exiting)
		m_ExitTimeline.Update(dt);
	else
		m_Timeline.Update(dt);

	//World・空・夜明けは、切り替えの途中でも動かし続ける（FadeUpdate::KeepUpdating で頼んでいるので）
	m_World.Update(dt);

	//夜明け（ImGui で固定している間は、その値のまま）
	if (!m_OverrideDay)
		m_Day = m_DaySpring.Update(dt);
	ApplyDayNight(m_Day);

	m_Skyplate.SetCamera(m_World.GetActiveCamera());
	m_Skyplate.Update(dt);

	//退場の演出中・切り替えを頼んだ後は、もう一度押しても何もしない（二重にシーンを切り替えない）
	const Timeline::Section* section = m_Timeline.GetCurrentSection();
	const bool introPlaying = section != nullptr && section->Name == "導入";
	const bool logoArriving = section != nullptr && section->Name == "ロゴ出現";

	if (!m_Exiting && !m_Leaving && (Keyboard_IsKeyDownTrigger(KK_ENTER) || Keyboard_IsKeyDownTrigger(KK_SPACE)))
	{
		if (introPlaying)
			m_Timeline.SkipTo("ロゴ出現");      //導入を飛ばして、ロゴを出す
		else if (logoArriving)
			m_ExitRequested = true;             //ロゴが降りてくる途中: 定位置に着いてから落とす（予約）
		else
			StartExit();
	}

	//予約していた退場: ロゴが定位置に着いた（「ロゴ出現」が終わった）ら始める
	if (m_ExitRequested && !m_Exiting && !m_Leaving && !introPlaying && !logoArriving)
		StartExit();

	m_Logo.SetScale(m_LogoScaleSpringX.Update(dt), m_LogoScaleSpringY.Update(dt));
}


void TitleScene::Draw()
{
	m_World.ApplyCamera();

	m_Skyplate.Draw();
	m_World.Draw();

	Renderer::Set2D();
	if (m_ShowLogo)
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

	//水面の見た目
	//夜明け
	if (ImGui::CollapsingHeader(U8("夜明け")))
	{
		ImGui::Checkbox(U8("明るさを手で決める"), &m_OverrideDay);
		ImGui::SliderFloat(U8("昼の明るさ（0 夜 / 1 朝）"), &m_Day, 0.0f, 1.3f);
		if (ImGui::Button(U8("夜に戻す")))
		{
			m_DaySpring.SetCurrent(0.0f);
			m_DaySpring.SetVelocity(0.0f);
			m_DaySpring.SetTarget(0.0f);
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("夜明け！")))
			m_DaySpring.SetTarget(1.0f);

		float stiffness = m_DaySpring.GetStiffness();
		float damping = m_DaySpring.GetDamping();
		if (ImGui::DragFloat(U8("バネの硬さ"), &stiffness, 0.5f, 1.0f, 400.0f))
			m_DaySpring.SetStiffness(stiffness);
		if (ImGui::DragFloat(U8("バネのブレーキ"), &damping, 0.05f, 0.0f, 40.0f))
			m_DaySpring.SetDamping(damping);

		ImGui::ColorEdit3(U8("夜の空"), &m_DayNight.NightSky.r);
		ImGui::ColorEdit3(U8("夜の地面"), &m_DayNight.NightGround.r);
	}

	if (ImGui::CollapsingHeader(U8("水面")))
	{
		WaterSettings& water = m_Water->GetSettings();

		if (ImGui::Button(U8("波紋を起こす")))
			m_Water->StartRipple(LakeCenter.x, LakeCenter.z);

		for (int i = 0; i < WaterSettings::WaveCount; ++i)
		{
			ImGui::PushID(i);
			ImGui::Text(U8("波 %d"), i + 1);
			ImGui::DragFloat2(U8("向き"), &water.Waves[i].DirectionX, 0.01f, -1.0f, 1.0f);
			ImGui::DragFloat(U8("波長"), &water.Waves[i].Wavelength, 0.1f, 0.5f, 60.0f);
			ImGui::DragFloat(U8("高さ"), &water.Waves[i].Amplitude, 0.01f, 0.0f, 3.0f);
			ImGui::DragFloat(U8("速さ"), &water.Waves[i].Speed, 0.05f, -10.0f, 10.0f);
			ImGui::PopID();
		}

		ImGui::SeparatorText(U8("波紋"));
		ImGui::DragFloat(U8("波紋の高さ"), &water.RippleStrength, 0.01f, 0.0f, 5.0f);
		ImGui::DragFloat(U8("広がる速さ"), &water.RippleSpeed, 0.1f, 0.0f, 60.0f);
		ImGui::DragFloat(U8("輪の間隔"), &water.RippleWavelength, 0.05f, 0.5f, 20.0f);
		ImGui::DragFloat(U8("消える速さ"), &water.RippleFade, 0.01f, 0.0f, 5.0f);
		ImGui::DragFloat(U8("後ろの弱まり"), &water.RippleTail, 0.005f, 0.0f, 2.0f);

		ImGui::SeparatorText(U8("岸辺"));
		ImGui::DragFloat(U8("波を弱める深さ"), &water.ShoreFadeDepth, 0.05f, 0.01f, 10.0f);
		ImGui::DragFloat(U8("境目のぼかし"), &water.EdgeFadeDistance, 0.01f, 0.01f, 5.0f);
		ImGui::DragFloat(U8("泡の幅"), &water.FoamWidth, 0.01f, 0.01f, 5.0f);
		ImGui::SliderFloat(U8("泡の濃さ"), &water.FoamStrength, 0.0f, 1.0f);

		ImGui::SeparatorText(U8("色"));
		ImGui::ColorEdit3(U8("水の色"), &water.WaterColor.x);
		ImGui::SliderFloat(U8("不透明度"), &water.BaseAlpha, 0.0f, 1.0f);
		ImGui::ColorEdit3(U8("夜空（地平線）"), &water.SkyHorizon.x);
		ImGui::ColorEdit3(U8("夜空（天頂）"), &water.SkyZenith.x);
		ImGui::SliderFloat(U8("映り込み"), &water.ReflectStrength, 0.0f, 1.0f);
		ImGui::SliderFloat(U8("星の多さ"), &water.StarDensity, 0.0f, 0.3f);

		Vector3 position = m_Water->GetTransform()->GetPosition();
		if (ImGui::DragFloat(U8("水位"), &position.y, 0.05f, -10.0f, 10.0f))
			m_Water->GetTransform()->SetPosition(position);
	}

	//湖から浮かぶ水の玉
	if (ImGui::CollapsingHeader(U8("水の玉")))
	{
		WaterBalls::Tuning& balls = m_WaterBalls->GetTuning();

		if (ImGui::Button(U8("形を切り替える")))
			m_WaterBalls->ToggleAllShapes();

		ImGui::DragFloat(U8("変形の硬さ"), &balls.MorphStiffness, 0.5f, 1.0f, 400.0f);
		ImGui::DragFloat(U8("変形のブレーキ"), &balls.MorphDamping, 0.05f, 0.0f, 40.0f);
		ImGui::SliderFloat(U8("ぷるぷる"), &balls.Wobble, 0.0f, 0.3f);
	}

	//島の上を漂う蛍の光（色・速さ・ゆれ幅は、次に生まれる蛍から効く）
	if (m_Fireflies && ImGui::CollapsingHeader(U8("蛍の光")))
	{
		ParticleTemper& fireflies = m_Fireflies->GetTemper();

		ImGui::SeparatorText(U8("光の形"));
		ImGui::SliderFloat(U8("芯の大きさ"), &fireflies.GlowCoreRadius, 0.01f, 0.5f);
		ImGui::SliderFloat(U8("芯の白さ"), &fireflies.GlowCoreWhiteness, 0.0f, 1.0f);
		ImGui::SliderFloat(U8("輪の明るさ"), &fireflies.GlowHaloStrength, 0.0f, 2.0f);
		ImGui::SliderFloat(U8("輪の消え方"), &fireflies.GlowHaloFalloff, 1.0f, 20.0f);

		ImGui::SeparatorText(U8("色・明滅"));
		ImGui::DragFloatRange2(U8("彩度"), &fireflies.MinSaturation, &fireflies.MaxSaturation, 0.01f, 0.0f, 1.0f);
		ImGui::SliderFloat(U8("明滅の深さ"), &fireflies.FlickerAmount, 0.0f, 1.0f);
		ImGui::DragFloatRange2(U8("明滅の速さ"), &fireflies.MinFlickerSpeed, &fireflies.MaxFlickerSpeed, 0.05f, 0.0f, 10.0f);

		ImGui::SeparatorText(U8("動き"));
		ImGui::DragFloat3(U8("ゆれ幅"), &fireflies.WanderAmplitude.x, 0.05f, 0.0f, 10.0f);
		ImGui::DragFloatRange2(U8("ゆれの速さ"), &fireflies.MinWanderSpeed, &fireflies.MaxWanderSpeed, 0.02f, 0.0f, 5.0f);
		ImGui::DragFloatRange2(U8("大きさ（始め）"), &fireflies.MinStartScale, &fireflies.MaxStartScale, 0.05f, 0.1f, 10.0f);
	}

	//地面の端からこぼれる水
	if (m_Waterfall && ImGui::CollapsingHeader(U8("空へ昇る水")))
	{
		if (ImGui::Button(U8("こぼす")))
			m_Waterfall->Play();
		ImGui::SameLine();
		if (ImGui::Button(U8("止める")))
			m_Waterfall->Stop();
	}

	ImGui::End();
}
