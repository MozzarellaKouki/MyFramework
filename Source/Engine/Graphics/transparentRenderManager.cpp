#include "Engine/Core/main.h"
#include "Engine/Graphics/transparentRenderManager.h"

#include "Engine/Components/sprite3DComponent.h"
#include "Engine/Components/particleEmitterComponent.h"
#include "Engine/Particle/particle.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Object/transform.h"

#include <algorithm>


void TransparentRenderManager::AddSprite(Sprite3DComponent* sprite)
{
    if (sprite && std::find(m_Sprites.begin(), m_Sprites.end(), sprite) == m_Sprites.end())
        m_Sprites.push_back(sprite);
}

void TransparentRenderManager::RemoveSprite(Sprite3DComponent* sprite)
{
    std::erase(m_Sprites, sprite);
}

void TransparentRenderManager::AddEmitter(ParticleEmitterComponent* emitter)
{
    if (emitter && std::find(m_Emitters.begin(), m_Emitters.end(), emitter) == m_Emitters.end())
        m_Emitters.push_back(emitter);
}

void TransparentRenderManager::RemoveEmitter(ParticleEmitterComponent* emitter)
{
    std::erase(m_Emitters, emitter);
}


float TransparentRenderManager::DistanceSquared(const Vector3& position) const
{
    const float dx = position.x - m_CameraPosition.x;
    const float dy = position.y - m_CameraPosition.y;
    const float dz = position.z - m_CameraPosition.z;
    return dx * dx + dy * dy + dz * dz;
}


void TransparentRenderManager::SubmitParticle(ParticleEmitterComponent* emitter, Particle* particle)
{
    if (!emitter || !particle)
        return;

    DrawItem item;
    item.type = DrawType::Particle;
    item.emitter = emitter;
    item.particle = particle;
    item.distanceSquared = DistanceSquared(particle->Position);

    m_DrawItems.push_back(item);
}


void TransparentRenderManager::Draw(const Camera* camera)
{
    if (!camera)
        return;

    m_CameraPosition = camera->GetTransform()->GetPosition();
    m_DrawItems.clear();

    //描くものを集める
    for (auto* sprite : m_Sprites)
    {
        if (!sprite->IsVisible())
            continue;

        DrawItem item;
        item.type = DrawType::Sprite;
        item.sprite = sprite;
        item.distanceSquared = DistanceSquared(sprite->GetPosition());

        m_DrawItems.push_back(item);
    }

    for (auto* emitter : m_Emitters)
    {
        emitter->SubmitParticles(*this);
    }

    //遠い順に並べて描く
    std::sort(m_DrawItems.begin(), m_DrawItems.end(),
        [](const DrawItem& a, const DrawItem& b)
        {
            return a.distanceSquared > b.distanceSquared;
        });

    for (auto& item : m_DrawItems)
    {
        switch (item.type)
        {
        case DrawType::Sprite:
            item.sprite->RenderTransparent();
            break;

        case DrawType::Particle:
            item.emitter->RenderParticle(*item.particle);
            break;
        }
    }
}
