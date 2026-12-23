#pragma once


#include "../engine/vector.h"
#include "../engine/matrix.h"

class PhysicsShape;


//
// Collision information
//
enum COLLISION_RESPONSE
{
    COLLISION_RESPONSE_NONE,
    COLLISION_RESPONSE_IMPULSE,
};
struct CollisionData
{
    vector3 a_normal; // the normal to the face that collided on A
    vector3 b_normal; // the normal to the face that collided on B
    vector3 penetrationDirection;
    float   depth;
    bool success = false;
};
struct Collision
{
    class Physics* a;
    class Physics* b;
    CollisionData data;
};

//
// Static physics data for an object (set at construction, never changes)
//
struct StaticPhysicsData
{
    vector3 m_gravity;
    vector3 m_initialPosition;
    vector3 m_initialRotation;
    vector3 m_initialVelocity;

    float   m_mass = 0.0f;
    float   m_elasticity = 0.0f;
    float   m_staticFrictionCoeff = 0.0f; // for colliding objects
    float   m_dynamicFrictionCoeff = 0.0f; // for sliding objects
    float   m_rollingFrictionCoeff = 0.0f;
    COLLISION_RESPONSE m_collisionResponseType = COLLISION_RESPONSE_NONE;

    float   m_momentOfInertia = 0.0f;
    matrix3 m_inertiaTensor;
    matrix3 m_inverseInertiaTensor;
};

void Physics_WakeAll();

//
// Physics
//   For objects that exist in the physics sim, this describes the necessary parameters for them to
//   interact and be interacted with other objects
//
class Physics
{
public:
    Physics(PhysicsShape* shape, const StaticPhysicsData& physicsData);
    ~Physics();

public:
    void      Reset();
    void      Update(float dt);
    void      UpdateRest(float dt);
    void      AdvanceSweep(float time);
    void      WakeUp();
    bool      IsAtRest() const { return m_atRest; }
    bool      IsDisturbedBy(const Physics& other, const vector3& n, float dt) const;

    vector3 GetPosition() const { return m_position; }
    vector3 GetSweepStart() const { return m_sweepStart; }
    quaternion GetRotation() const { return m_orientation; }
    matrix4 GetTransform() const  { 
        // todo: should already have this...
        matrix4 transform;
        transform.translate(m_position);
        transform.rotate(m_orientation);
        return transform;
    }
    COLLISION_RESPONSE GetCollisionResponse() const { return m_static.m_collisionResponseType; }
    const PhysicsShape* GetPhysicsShape() const { return m_physicsShape; }
    float GetElasticity() const { return m_static.m_elasticity; }
    float GetInverseMass() const;
    vector3 GetVelocity() const { return m_linearMomentum * GetInverseMass(); }
    vector3 GetContactArm(const vector3& n) const;
    vector3 GetAngularVelocity() const;
    float GetInverseInertiaAboutAxis(const vector3& axis) const;
    vector3 GetVelocityAtContact(const vector3& n) const;
    float GetInverseMassAtPoint(const vector3& r, const vector3& direction) const;
    
    void ApplyImpulseResponse(CollisionData& data, vector3 normal, vector3 otherVelocity, vector3 otherAngularVelocity, float otherInverseMass, float elasticity, const Physics& other);

#ifdef TEST_PROGRAM
    void SetPosition(const vector3& v) { m_position = v; WakeUp(); Physics_WakeAll(); }
    void SetRotation(const vector3& v) { m_orientation = quaternion::from_euler(v.x, v.y, v.z); WakeUp(); Physics_WakeAll(); }
#endif
private:
    // constant, for reference
    const PhysicsShape* m_physicsShape;
    const StaticPhysicsData  m_static;

    vector3   m_position;
    vector3   m_sweepStart;
    quaternion m_orientation;
    vector3   m_linearMomentum;
    vector3   m_angularMomentum;

    bool      m_atRest = false;
    float     m_restTime = 0.0f;
    vector3   m_restPosition;
    quaternion m_restOrientation;
};



// C-Style interface
void Physics_Update(float dt);


struct CollisionParams
{
    const PhysicsShape* a;
    const PhysicsShape* b;
    matrix4  aTransform;
    matrix4  bTransform;
};
bool DetectCollision(const CollisionParams& params, bool is3D, CollisionData* outCollision);



// separated out for testing purposes
#ifdef TEST_PROGRAM
enum COLLISION_RESULT
{
    COLLISION_RESULT_NONE,

    COLLISION_RESULT_OVERLAP,
    COLLISION_RESULT_NO_OVERLAP,
    COLLISION_RESULT_CONTINUE,
};
COLLISION_RESULT DetectCollisionStep(const CollisionParams& params, bool is3D, struct Simplex& simplex);
bool FindIntersectionPoints(const CollisionParams& params, Simplex& simplex, int max_steps, bool is3D, CollisionData* outCollision);
vector3 GetSearchDirection(const struct Simplex& simplex);
#endif