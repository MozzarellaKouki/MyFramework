#pragma once

#include "Engine/Object/component.h"
#include "Engine/Graphics/polygon2D.h"
#include "Engine/Object/transform.h"
#include "Engine/Components/spriteAnimationComponent.h"

#include <vector>
#include <memory>

class Sprite2DComponent : public Component
{
private:
	std::unique_ptr<Polygon2D> m_Sprite{};
	Transform* m_Transform{};

	bool m_Visible = true;
	

public:
	void Init() override;
	void Draw() override;

	void SetSprite(const wchar_t* path);
	void ApplyAnimation();

};
 

