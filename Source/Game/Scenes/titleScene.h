#pragma once
#include "Engine/Scene/sceneManager.h"
#include "Engine/Animation/timeline.h"
#include "Engine/Animation/cameraPath.h"
#include "Engine/Graphics/polygon2D.h"
#include "Engine/Core/mathUtils.h"
#include "Game/Objects/skyPlate.h"
#include "Engine/Animation/spring.h"

class Camera;
class Water;
class Waterfall;
class WaterBalls;
class ParticleEmitterComponent;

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
	bool m_Leaving = false;        //シーン切り替えを頼んだ後は、もう何もしない
	bool m_ShowLogo = true;        //デバッグ用（H キーで切り替え）

	Spring m_LogoScaleSpringX;      //ロゴのバネで弾む演出用
	Spring m_LogoScaleSpringY;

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
