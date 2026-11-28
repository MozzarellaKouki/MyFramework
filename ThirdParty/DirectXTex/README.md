# DirectXTex

テクスチャ（PNG、DDS など）の読み込みに使っている Microsoft のライブラリ。

- 入手元: https://github.com/microsoft/DirectXTex
- バージョン: DIRECTX_TEX_VERSION 202（DirectXTex.h に記載）
- ライセンス: MIT（LICENSE を参照。同梱する時は LICENSE も一緒に置くこと）

## 中身
- DirectXTex.h / DirectXTex.inl : ヘッダー（`#include "ThirdParty/DirectXTex/DirectXTex.h"`）
- lib/DirectXTex_Debug.lib, lib/DirectXTex_Release.lib : ビルド済みライブラリ（x64）
  - Engine/Core/main.h の `#pragma comment(lib, ...)` でリンクする
  - 検索パスはプロジェクト設定の「追加のライブラリディレクトリ」に `$(ProjectDir)ThirdParty\DirectXTex\lib`
