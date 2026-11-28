#pragma once

#include "Engine/Graphics/PostEffect/postEffect.h"
#include "Engine/Graphics/PostEffect/fullscreenQuad.h"

//--------------------------------------------------------------
// RadialBlur
//
// 画面の中心から外へ流れるブラー＋色収差＋周辺減光。スピード感や衝撃の演出用。
// 強さ（PostEffect::SetIntensity）がブラー、色収差と周辺減光は個別に設定する。
// 普段は ScreenFX が値を決めるので、直接触る必要はない。
//--------------------------------------------------------------
class RadialBlur : public PostEffect
{
private:
    FullscreenQuad m_Quad;
    float m_Chromatic = 0.0f;
    float m_Vignette = 0.0f;

public:
    void Init() override;
    void Uninit() override;
    void Draw(ID3D11ShaderResourceView* source, RenderTexture& destination) override;

    void SetChromatic(float chromatic) { m_Chromatic = chromatic; }
    void SetVignette(float vignette) { m_Vignette = vignette; }
};
