#pragma once
#include <cmath>

//--------------------------------------------------------------
// SquareToDisc（四角の中の点を、円の中へ写す）
//
// マス目（四角）で作った地面や水面を、丸い形に曲げるのに使う。
// 地面・浮島の下側・水面が、みんなこれを通るので、縁の形がぴったりそろう。
//
// 式（楕円グリッド写像）: 四角 -1〜1 の点 (x, z) を
//   x' = x · √(1 - z²/2)
//   z' = z · √(1 - x²/2)
// に写す。
//
// 四角の辺が、ちょうど半径 1 の円になる確かめ（右の辺 x = 1 の場合）:
//   x' = √(1 - z²/2),  z' = z · √(1/2)
//   x'² + z'² = (1 - z²/2) + z²/2 = 1     ← どの z でも半径 1
// 真ん中あたり（x, z が小さい）は √(1 - 小さい数) ≒ 1 なので、ほとんど動かない。
// 角 (1, 1) は (0.707, 0.707) に寄る（円の上の 45° の点）。
//--------------------------------------------------------------
inline void SquareToDisc(float& x, float& z, float halfWidth, float halfDepth)
{
    //-1〜1 にそろえてから写し、元の大きさに戻す
    const float u = x / halfWidth;
    const float v = z / halfDepth;

    x = u * std::sqrt(1.0f - v * v * 0.5f) * halfWidth;
    z = v * std::sqrt(1.0f - u * u * 0.5f) * halfDepth;
}


//--------------------------------------------------------------
// DiscToSquare（SquareToDisc の逆。円の中の点を、四角のどこから来たかに戻す）
//
// 曲げた地面の上の点が「元のマス目のどこか」を知りたい時に使う（真下の地面の高さを調べる等）。
//
// 式: 円の中の点 (u, v)（半径 1 にそろえたもの）から、四角の点 (x, z) は
//   x = ½√(2 + u² - v² + 2√2·u) - ½√(2 + u² - v² - 2√2·u)
//   z = ½√(2 - u² + v² + 2√2·v) - ½√(2 - u² + v² - 2√2·v)
// （SquareToDisc の2つの式を x, z について解くと出てくる。途中は長いので結果だけ）
//
// 検算1: 右端 (u, v) = (1, 0)
//   x = ½√(3 + 2√2) - ½√(3 - 2√2) = ½(√2 + 1) - ½(√2 - 1) = 1    （√(3 ± 2√2) = √2 ± 1）
// 検算2: 円の 45° の点 (0.707, 0.707) は、四角の角 (1, 1) に戻る
//   x = ½√(2 + 0 + 2) - ½√(2 + 0 - 2) = ½·2 - 0 = 1
//
// 円の外の点を入れると √ の中がマイナスになることがあるので、0 で止めている（結果は四角の外になる）
//--------------------------------------------------------------
inline void DiscToSquare(float& x, float& z, float halfWidth, float halfDepth)
{
    const float u = x / halfWidth;
    const float v = z / halfDepth;
    const float twoRootTwo = 2.0f * 1.41421356f;

    auto root = [](float value) { return std::sqrt(value > 0.0f ? value : 0.0f); };

    const float uu = u * u;
    const float vv = v * v;
    x = (0.5f * root(2.0f + uu - vv + twoRootTwo * u) - 0.5f * root(2.0f + uu - vv - twoRootTwo * u)) * halfWidth;
    z = (0.5f * root(2.0f - uu + vv + twoRootTwo * v) - 0.5f * root(2.0f - uu + vv - twoRootTwo * v)) * halfDepth;
}
