#include "Engine/Core/main.h"
#include "Engine/Resource/textureManager.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/texture.h"

ID3D11ShaderResourceView* TextureManager::Load(const std::wstring& fileName)
{
    const Handle<Texture> handle = ResourceManager::Load<Texture>(fileName, ResourceScope::Global);

    Texture* texture = ResourceManager::Get(handle);
    assert(texture && "テクスチャの読み込みに失敗（出力ウィンドウ参照）");

    return texture ? texture->GetSRV() : nullptr;
}
