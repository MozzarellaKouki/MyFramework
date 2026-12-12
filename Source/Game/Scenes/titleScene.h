#pragma once
#include "Engine/Scene/sceneManager.h"
#include "Engine/Animation/timeline.h"
#include "Engine/Animation/cameraPath.h"
#include "Engine/Graphics/polygon2D.h"
#include "Engine/Core/mathUtils.h"
#include "Game/Objects/skyPlate.h"
#include "Engine/Animation/spring.h"
#include <vector>

class Camera;
class Water;
class Waterfall;
class WaterBalls;
class ParticleEmitterComponent;
class MeshRendererComponent;

//--------------------------------------------------------------
// TitleScene
//
// タイトルは時間で進む台本（Timeline）で動く。
//   導入（カメラが飛ぶ） → ロゴ → 待機 → 最初に戻る（フェードしてシーンを作り直す）
// 入力: 導入中の決定キーはロゴまで飛ばす。それ以降の決定キーでゲームへ
//--------------------------------------------------------------
class TitleScene : public Scene
{
private:
	Camera* m_Camera = nullptr;    //持ち主は World
	Water* m_Water = nullptr;      //持ち主は World
	Waterfall* m_Waterfall = nullptr;  //持ち主は World
	WaterBalls* m_WaterBalls = nullptr;  //持ち主は World
	ParticleEmitterComponent* m_Fireflies = nullptr;  //蛍の光。持ち主は World（のオブジェクト）
	SkyPlate m_Skyplate;
	Polygon2D m_Logo;              //仮のロゴ（今は Title.png）。ロゴを作ったら差し替える

	CameraPath m_IntroPath;        //導入でカメラがなぞる道
	Timeline m_Timeline;
	float m_IdleTime = 0.0f;       //導入の後、カメラが漂い始めてからの秒数
	bool m_Leaving = false;        //シーン切り替えを頼んだ後（暗くなる間も背景は動くが、台本と入力は止める）
	bool m_ShowLogo = true;        //デバッグ用（H キーで切り替え）

	Spring m_LogoScaleSpringX;      //ロゴのバネで弾む演出用
	Spring m_LogoScaleSpringY;

	//--- 夜明け（導入は夜。ロゴが出ると同時に、一気に朝になる） ---
	//  昼の明るさ day: 0 = 夜, 1 = 朝。バネで動かすので、一瞬 1 を超えて「まぶしく光る」
	struct DayNightSettings
	{
		Color NightSky = { 0.10f, 0.12f, 0.30f, 1.0f };     //夜の空に掛ける色（昼の空の画像を暗い青に沈める）
		Color NightGround = { 0.22f, 0.24f, 0.42f, 1.0f };  //夜の地面に掛ける色（月明かりの青）
	};
	DayNightSettings m_DayNight;
	Spring m_DaySpring;             //day を動かすバネ（行き過ぎる分が、朝の光の「まぶしさ」になる）
	float m_Day = 0.0f;             //今の day（バネの値）
	bool m_OverrideDay = false;     //デバッグ用: ImGui の値で day を固定する

	//夜明けで色を変える地面たち（持ち主は World）。元の色に夜の色を掛けて使う
	struct TintTarget
	{
		MeshRendererComponent* Renderer = nullptr;
		DirectX::XMFLOAT4 BaseColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	};
	std::vector<TintTarget> m_GroundTints;

	//--- ゲームスタート（退場）の演出 ---
	Timeline m_ExitTimeline;        //決定キーを押してから使う、退場だけの台本
	bool m_Exiting = false;         //退場の演出中か
	float m_ExitStartY = 0.0f;      //落ち始める時のロゴの y（定位置。ここから跳ねて落ちる）
	bool m_ExitRequested = false;   //ロゴが降りてくる途中で押された（着いたら退場を始める）
	void StartExit();

	void AddGroundTint(MeshRendererComponent* renderer);
	void ApplyDayNight(float day);  //空・地面・蛍に、day の明るさを反映する

	void BuildTimeline();
	void SetCamera(const Vector3& position, const Vector3& target);
	void UpdateIdleCamera();       //導入の後、終点の近くでゆっくり漂う

public:
	void Init() override;
	void Update() override;
	void Draw() override;
	void Uninit() override;
	void DrawDebugUI() override;
};
