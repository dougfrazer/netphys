#pragma once

#include "physics.h"
#include "physics_shape.h"
#include "render_mesh.h"

class EngineObject
{
public:
    EngineObject(PhysicsShape* physicsShape, const StaticPhysicsData& physicsData, RenderMesh* renderMesh)
        : m_physicsShape(physicsShape)
        , m_physics(physicsShape, physicsData)
        , m_renderMesh(renderMesh)
    {
    }

public:
    PhysicsShape* m_physicsShape;
    Physics m_physics;
    RenderMesh* m_renderMesh;
};
