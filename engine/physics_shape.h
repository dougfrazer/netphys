#pragma once

#include "vector.h"
#include "matrix.h"

class PhysicsShape
{
public:
    // Support: Get further point in this shape in the direction specified (using the transform to world space specified)
    virtual vector3 GetPointFurthestInDirection(const vector3& dir, const matrix4& world) const = 0;
};
//******************************************************************************
class SpherePhysicsShape : public PhysicsShape
{
public:
    SpherePhysicsShape(float radius);
    vector3 GetPointFurthestInDirection(const vector3& dir, const matrix4& world) const override;
public:
    const float m_radius;
};
//******************************************************************************
class CapsulePhysicsShape : public PhysicsShape
{
public:
    CapsulePhysicsShape(float radius, const vector3& start, const vector3& end);
    vector3 GetPointFurthestInDirection(const vector3& dir, const matrix4& world) const override;
public:
    const float m_radius;
    const vector3 m_start;
    const vector3 m_end;
};
//******************************************************************************
class BoxPhysicsShape : public PhysicsShape
{
public:
    BoxPhysicsShape(float width, float depth, float height);
    vector3 GetPointFurthestInDirection(const vector3& dir, const matrix4& world) const override;
public:
    const vector3 m_halfSides;
};
