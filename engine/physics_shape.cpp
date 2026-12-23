#include "physics_shape.h"

//-------------------------------------------------------------------------------------------------
// Sphere
//-------------------------------------------------------------------------------------------------
SpherePhysicsShape::SpherePhysicsShape(float radius)
    : m_radius(radius)
{
}
//-------------------------------------------------------------------------------------------------
vector3 SpherePhysicsShape::GetPointFurthestInDirection(const vector3& dir, const matrix4& world) const
{
    const vector3 center = world * vector3();
    return center + dir.normalize() * m_radius;
}

//-------------------------------------------------------------------------------------------------
// Capsule
//-------------------------------------------------------------------------------------------------
CapsulePhysicsShape::CapsulePhysicsShape(float radius, const vector3& start, const vector3& end)
    : m_radius(radius)
    , m_start(start)
    , m_end(end)
{
}

//-------------------------------------------------------------------------------------------------
vector3 CapsulePhysicsShape::GetPointFurthestInDirection(const vector3& dir, const matrix4& world) const
{
    const vector3 start = world * m_start;
    const vector3 end = world * m_end;
    const vector3 center = dir.dot(end) > dir.dot(start) ? end : start;
    return center + dir.normalize() * m_radius;
}

//-------------------------------------------------------------------------------------------------
// Box
//-------------------------------------------------------------------------------------------------
BoxPhysicsShape::BoxPhysicsShape(float width, float depth, float height)
    : m_halfSides(width / 2.0f, height / 2.0f, depth / 2.0f)
{
}
//-------------------------------------------------------------------------------------------------
vector3 BoxPhysicsShape::GetPointFurthestInDirection(const vector3& dir, const matrix4& world) const
{
    const vector3 xAxis(world.x1, world.y1, world.z1);
    const vector3 yAxis(world.x2, world.y2, world.z2);
    const vector3 zAxis(world.x3, world.y3, world.z3);

    vector3 corner;
    corner.x = dir.dot(xAxis) > 0.0f ? m_halfSides.x : -m_halfSides.x;
    corner.y = dir.dot(yAxis) > 0.0f ? m_halfSides.y : -m_halfSides.y;
    corner.z = dir.dot(zAxis) > 0.0f ? m_halfSides.z : -m_halfSides.z;
    return world * corner;
}
