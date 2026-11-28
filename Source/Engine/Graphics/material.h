#pragma once
#include "Engine/Core/main.h"
#include "Engine/Resource/resourceHandle.h"
#include "Engine/Graphics/texture.h"

struct MaterialData
{
    DirectX::XMFLOAT4 color = { 1,1,1,1 };
    Handle<Texture> texture;
};