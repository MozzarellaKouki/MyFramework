#pragma once

//--------------------------------------------------------------
// Easing：0〜1 の進み具合 t を受け取り、変化のつけ方を変えて 0〜1 で返す
//   例: m_Logo.SetAlpha(Easing::OutCubic(t));
// 
// 参照元： https://easings.net/ja
//--------------------------------------------------------------
namespace Easing
{
    inline float Linear(float t) 
    {
        return t; 
    }

    inline float InQuad(float t) 
    { 
        return t * t; 
    }

    inline float OutQuad(float t) 
    {  
        return 1.0f - InQuad(1.0f -t);
    }

    inline float InOutQuad(float t) 
    {  
        return t < 0.5f 
            ? InQuad(t * 2.0f) / 2.0f 
            : 1.0f - InQuad((1.0f - t) * 2.0f) / 2.0f;
    }

    inline float InCubic(float t) 
    { 
        return t * t * t; 
    }

    inline float OutCubic(float t) 
    {
        return 1.0f - InCubic(1.0f - t);
    }

    inline float InOutCubic(float t) 
    {
        return t < 0.5f
            ? InCubic(t * 2.0f) / 2.0f
            : 1.0f - InCubic((1.0f - t) * 2.0f) / 2.0f; 
    }

    inline float OutBack(float t)
    {
        const float c1 = 1.70158f;
        const float c3 = c1 + 1.0f;
        return 1 + c3 * ((t - 1.0f) * (t - 1.0f) * (t - 1.0f)) + c1 * ((t - 1.0f) * (t - 1.0f));
    }

}