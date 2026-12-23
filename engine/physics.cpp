#include "physics.h"

#include "physics_shape.h"
#include <vector>
#include <list>

#define DEBUG_ENERGY 0

static std::vector<Physics*> s_physicsList(0);

constexpr float REST_DISTANCE = 0.02f;
constexpr float REST_ANGLE = 0.02f;
constexpr float REST_TIME = 0.5f;
constexpr float WAKE_SPEED = 0.04f;
constexpr float SWEEP_STEP = 0.1f;
constexpr int MAX_SWEEPS = 32;

Physics::Physics(PhysicsShape* shape, const StaticPhysicsData& physicsData)
    : m_physicsShape(shape)
    , m_static(physicsData)
{
    m_position = physicsData.m_initialPosition;
    m_sweepStart = m_position;
    m_orientation = quaternion::from_euler(physicsData.m_initialRotation.x, physicsData.m_initialRotation.y, physicsData.m_initialRotation.z);
    m_linearMomentum = physicsData.m_initialVelocity * physicsData.m_mass;
    WakeUp();
    s_physicsList.push_back(this);
}

Physics::~Physics()
{
    // TODO: remove them from the list
}

float Physics::GetInverseMass() const
{
    if (m_atRest || m_static.m_collisionResponseType == COLLISION_RESPONSE_NONE || FloatEquals(m_static.m_mass, 0.0f))
    {
        return 0.0f;
    }
    return 1.0f / m_static.m_mass;
}

vector3 Physics::GetContactArm(const vector3& n) const
{
    const vector3 point = m_physicsShape->GetPointFurthestInDirection(-n, GetTransform());
    return n * n.dot(point - m_position);
}

vector3 Physics::GetAngularVelocity() const
{
    if (GetInverseMass() == 0.0f)
    {
        return vector3();
    }
    return m_static.m_inverseInertiaTensor * m_angularMomentum;
}

float Physics::GetInverseInertiaAboutAxis(const vector3& axis) const
{
    if (GetInverseMass() == 0.0f)
    {
        return 0.0f;
    }
    return (m_static.m_inverseInertiaTensor * axis).dot(axis);
}

vector3 Physics::GetVelocityAtContact(const vector3& n) const
{
    const vector3 w = m_static.m_inverseInertiaTensor * m_angularMomentum;
    return GetVelocity() + w.cross(GetContactArm(n));
}

float Physics::GetInverseMassAtPoint(const vector3& r, const vector3& direction) const
{
    if (GetInverseMass() == 0.0f)
    {
        return 0.0f;
    }
    return GetInverseMass() + ((m_static.m_inverseInertiaTensor * r.cross(direction)).cross(r)).dot(direction);
}

void Physics::WakeUp()
{
    m_atRest = false;
    m_restTime = 0.0f;
    m_restPosition = m_position;
    m_restOrientation = m_orientation;
}

void Physics_WakeAll()
{
    for (auto it = s_physicsList.begin(); it != s_physicsList.end(); ++it)
    {
        Physics* phys = *it;
        if (phys->IsAtRest())
        {
            phys->WakeUp();
        }
    }
}

bool Physics::IsDisturbedBy(const Physics& other, const vector3& n, float deltaTime) const
{
    const vector3 v = other.GetVelocityAtContact(-n) - other.m_static.m_gravity * deltaTime;
    const float speedInto = v.dot(n);
    const vector3 vt = v - n * speedInto;
    return other.GetInverseMass() > 0.0f && (speedInto > WAKE_SPEED || vt.magnitude() > WAKE_SPEED);
}

void Physics::UpdateRest(float deltaTime)
{
    if (m_atRest)
    {
        return;
    }

    const quaternion turn = m_orientation * m_restOrientation.inverse();
    const float angle = 2.0f * vector3(turn.x, turn.y, turn.z).magnitude();
    if ((m_position - m_restPosition).magnitude() > REST_DISTANCE || angle > REST_ANGLE)
    {
        m_restTime = 0.0f;
        m_restPosition = m_position;
        m_restOrientation = m_orientation;
        return;
    }

    m_restTime += deltaTime;
    if (m_restTime >= REST_TIME)
    {
        m_atRest = true;
        m_linearMomentum = vector3();
        m_angularMomentum = vector3();
    }
}

//-------------------------------------------------------------------------------------------------
void Physics::ApplyImpulseResponse(CollisionData& data, vector3 n, vector3 otherVelocity, vector3 otherAngularVelocity, float otherInverseMass, float elasticity, const Physics& other)
{
    if (m_atRest)
    {
        return;
    }

    vector3 r = data.penetrationDirection;

    // Attempt to move the bodies out of the collision
    vector3 v = m_linearMomentum * (1.0f / m_static.m_mass);
    vector3 w = m_static.m_inverseInertiaTensor * m_angularMomentum;

    // Apply the forces to the bodies
    // rigid body impulse response
    vector3 velocityAtPoint = v + w.cross(r) - otherVelocity;
    float i = max(0.0f, -(1.0f + elasticity) * velocityAtPoint.dot(n));
    float k = (1.0f / m_static.m_mass) + otherInverseMass + ((m_static.m_inverseInertiaTensor * r.cross(n)).cross(r)).dot(n);
    float j = i / k;
    m_linearMomentum = m_linearMomentum + n * j;
    m_angularMomentum = m_angularMomentum + r.cross(n) * j;

    // now adjust the position so it is no longer colliding
    const float adjust = data.depth * 1.01f * GetInverseMass() / (GetInverseMass() + otherInverseMass);
    m_position = m_position + n * adjust;

    // apply friction
    const float staticFrictionCoeff = sqrt(m_static.m_staticFrictionCoeff * other.m_static.m_staticFrictionCoeff);
    const float dynamicFrictionCoeff = sqrt(m_static.m_dynamicFrictionCoeff * other.m_static.m_dynamicFrictionCoeff);
    if (staticFrictionCoeff > 0.0f || dynamicFrictionCoeff > 0.0f)
    {
        r = GetContactArm(n);
        v = m_linearMomentum * (1.0f / m_static.m_mass);
        velocityAtPoint = v + w.cross(r) - otherVelocity;
        float relVelNormal = velocityAtPoint.dot(n);
        vector3 vt = velocityAtPoint - n * relVelNormal; // velocity in directions other than contact normal
        if (!vt.IsNone())
        {
            vt = vt.normalize();
            float it = velocityAtPoint.dot(vt);
            float kt = GetInverseMassAtPoint(r, vt) + other.GetInverseMassAtPoint(other.GetContactArm(-n), vt);
            float frictionCoeff = (it / kt > staticFrictionCoeff * j ? dynamicFrictionCoeff : staticFrictionCoeff) * j;
            float jt = clamp(-it / kt, -frictionCoeff, frictionCoeff);
            m_linearMomentum = m_linearMomentum + vt * jt;
            m_angularMomentum = m_angularMomentum + r.cross(vt) * jt;
        }
    }

    const float rollingFrictionCoeff = sqrt(m_static.m_rollingFrictionCoeff * other.m_static.m_rollingFrictionCoeff);
    vector3 spin = w - otherAngularVelocity;
    if (rollingFrictionCoeff > 0.0f && !spin.IsNone())
    {
        const float spinSpeed = spin.magnitude();
        spin = spin.normalize();
        const float stopSpin = spinSpeed / (GetInverseInertiaAboutAxis(spin) + other.GetInverseInertiaAboutAxis(spin));
        m_angularMomentum = m_angularMomentum - spin * min(rollingFrictionCoeff * j, stopSpin);
    }

#if DEBUG_ENERGY
    if (!FloatEquals(m_static.m_mass, 0.0f))
    {
        vector3 vel = m_linearMomentum * (1.0f / m_static.m_mass);
        vector3 rot = m_static.m_inverseInertiaTensor * m_angularMomentum;
        float Ke_translate = 0.5f * m_static.m_mass * vel.magnitude() * vel.magnitude();
        float Pe_gravity = m_static.m_mass * m_static.m_gravity.magnitude() * m_position.y;
        float Ke_rotate = 0.5f * m_static.m_momentOfInertia * rot.magnitude() * rot.magnitude();
        printf("Kinetic Energy After: %f (tran=%f (P=%f,K=%f) | rot=%f)\n", Ke_translate + Ke_rotate + Pe_gravity, Ke_translate + Pe_gravity, Pe_gravity, Ke_translate, Ke_rotate);
    }
#endif
}
//-------------------------------------------------------------------------------------------------
// pushOut is a temporary solution to resolve collisions where we adjust the position so its no longer
// pertruding... ideally we could make it so we can re-run the sim until there are no collisions
//
// $TODO continuous-advancement
//
void OnCollision(Collision& data, bool pushOut, float dt)
{
    if (data.a->IsAtRest() && data.a->IsDisturbedBy(*data.b, data.data.b_normal, dt))
    {
        data.a->WakeUp();
    }
    if (data.b->IsAtRest() && data.b->IsDisturbedBy(*data.a, data.data.a_normal, dt))
    {
        data.b->WakeUp();
    }

    const vector3 aVelocity = data.a->GetVelocityAtContact(data.data.b_normal);
    const vector3 bVelocity = data.b->GetVelocityAtContact(data.data.a_normal);
    const vector3 aAngularVelocity = data.a->GetAngularVelocity();
    const vector3 bAngularVelocity = data.b->GetAngularVelocity();
    const float aInverseMass = data.a->GetInverseMass();
    const float bInverseMass = data.b->GetInverseMass();
    const float elasticity = max(data.a->GetElasticity(), data.b->GetElasticity());

    switch (data.a->GetCollisionResponse())
    {
        case COLLISION_RESPONSE_IMPULSE:
        {
            data.a->ApplyImpulseResponse(data.data, data.data.b_normal, bVelocity, bAngularVelocity, bInverseMass, elasticity, *data.b);
        }
        default:
            break;
    }

    switch (data.b->GetCollisionResponse())
    {
        case COLLISION_RESPONSE_IMPULSE:
        {
            data.b->ApplyImpulseResponse(data.data, data.data.a_normal, aVelocity, aAngularVelocity, aInverseMass, elasticity, *data.a);
        }
        default:
            break;
    }
}
//-------------------------------------------------------------------------------------------------
std::vector<Collision> GetCollisions(std::vector<Physics*> updateList)
{
    std::vector<Collision> collisions;
    for (auto it = updateList.begin(); it != updateList.end(); ++it)
    {
        for (auto innerIt = it; innerIt != updateList.end(); ++innerIt)
        {
            if (it == innerIt)
                continue; // can't collide with yourself
            Physics* a = *it;
            Physics* b = *innerIt;
            if (a->GetInverseMass() == 0.0f && b->GetInverseMass() == 0.0f)
                continue;
            CollisionData collisionData;
            CollisionParams p;
            p.a = a->GetPhysicsShape();
            #ifdef TEST_PROGRAM
            quaternion r = a->GetRotation();
            vector3 d = a->GetPosition();
            #endif
            p.aTransform = a->GetTransform();
            p.b = b->GetPhysicsShape();
            p.bTransform = b->GetTransform();
            if (DetectCollision(p, true, &collisionData))
            {
                collisions.push_back({ *it, *innerIt, collisionData });
            }
        }
    }
    return collisions;
}

//-------------------------------------------------------------------------------------------------
static bool GetSweptCollision(Physics* a, Physics* b, Collision& outCollision, float& outTime)
{
    const SpherePhysicsShape* sphere = dynamic_cast<const SpherePhysicsShape*>(a->GetPhysicsShape());
    if (!sphere)
    {
        return false;
    }

    const vector3 end = a->GetPosition();
    const vector3 motion = (end - a->GetSweepStart()) - (b->GetPosition() - b->GetSweepStart());
    const vector3 start = end - motion;
    const float step = SWEEP_STEP * sphere->m_radius;
    const float distance = motion.magnitude();
    if (distance <= step)
    {
        return false;
    }

    CollisionParams p;
    p.b = b->GetPhysicsShape();
    p.bTransform = b->GetTransform();

    const CapsulePhysicsShape capsule(sphere->m_radius, start, end);
    p.a = &capsule;
    if (!DetectCollision(p, true, nullptr))
    {
        return false;
    }

    const float timeStep = step / distance;
    float missTime = 0.0f;
    float hitTime = 1.0f;
    while (hitTime - missTime > timeStep)
    {
        const float time = (missTime + hitTime) * 0.5f;
        const CapsulePhysicsShape partial(sphere->m_radius, start, start + motion * time);
        p.a = &partial;
        if (DetectCollision(p, true, nullptr))
        {
            hitTime = time;
        }
        else
        {
            missTime = time;
        }
    }

    p.a = sphere;
    for (float time = hitTime; time <= 1.0f; time += timeStep)
    {
        CollisionData data;
        p.aTransform.set_translation(start + motion * time);
        if (DetectCollision(p, true, &data) && data.success)
        {
            const float speedInto = motion.dot(data.a_normal);
            if (speedInto <= 0.0f)
            {
                return false;
            }
            data.depth += speedInto * (1.0f - time);
            outCollision = { a, b, data };
            outTime = time;
            return true;
        }
    }
    return false;
}

static bool GetFirstSweptCollision(const std::vector<Physics*>& updateList, Collision& outCollision, float& outTime)
{
    bool found = false;
    for (auto it = updateList.begin(); it != updateList.end(); ++it)
    {
        for (auto innerIt = it + 1; innerIt != updateList.end(); ++innerIt)
        {
            Physics* a = *it;
            Physics* b = *innerIt;
            if (a->GetInverseMass() == 0.0f && b->GetInverseMass() == 0.0f)
                continue;
            Collision collision;
            float time;
            if ((GetSweptCollision(a, b, collision, time) || GetSweptCollision(b, a, collision, time)) && (!found || time < outTime))
            {
                found = true;
                outCollision = collision;
                outTime = time;
            }
        }
    }
    return found;
}

void Physics_Update(float dt)
{
    // update the objects dynamic physics state for the time passed
    for (auto it = s_physicsList.begin(); it != s_physicsList.end(); ++it)
    {
        Physics* phys = *it;
        phys->Update(dt);
    }

    Collision swept;
    float sweptTime;
    for (int i = 0; i < MAX_SWEEPS && GetFirstSweptCollision(s_physicsList, swept, sweptTime); i++)
    {
        for (auto it = s_physicsList.begin(); it != s_physicsList.end(); ++it)
        {
            (*it)->AdvanceSweep(sweptTime);
        }
        OnCollision(swept, true, dt);
    }

    // Check for collisions and apply responses to collisions
    std::vector<Collision> collisions = GetCollisions(s_physicsList);
    for (int i = 0; i < collisions.size(); i++)
    {
        OnCollision(collisions[i], true, dt);
    }

    for (auto it = s_physicsList.begin(); it != s_physicsList.end(); ++it)
    {
        Physics* phys = *it;
        phys->UpdateRest(dt);
    }
}

//-------------------------------------------------------------------------------------------------
void Physics::Reset()
{
    m_position = m_static.m_initialPosition;
    m_orientation = quaternion::from_euler(m_static.m_initialRotation.x, m_static.m_initialRotation.y, m_static.m_initialRotation.z);
    m_angularMomentum = { 0.0f };
    m_linearMomentum = m_static.m_initialVelocity * m_static.m_mass;
    WakeUp();
    Physics_WakeAll();
}

//-------------------------------------------------------------------------------------------------
void Physics::AdvanceSweep(float time)
{
    m_sweepStart = m_sweepStart + (m_position - m_sweepStart) * time;
}

void Physics::Update(float deltaTime)
{
    m_sweepStart = m_position;

    if (m_atRest)
    {
        return;
    }

    // update for gravity
    if (!m_static.m_gravity.IsNone())
    {
        m_linearMomentum = m_linearMomentum + (m_static.m_gravity * m_static.m_mass) * deltaTime;
    }

    // should probably be more explicit... but assume massless objects don't move
    if (!FloatEquals(m_static.m_mass, 0.0f))
    {
        // compute linear and angular velocity
        vector3 v = m_linearMomentum * (1.0f / m_static.m_mass);
        vector3 w = m_static.m_inverseInertiaTensor * m_angularMomentum;

        // update position based on velocities
        m_position = m_position + v * deltaTime;
        const quaternion spin(w.x, w.y, w.z, 0.0f);
        m_orientation = (m_orientation + spin * m_orientation * (0.5f * deltaTime)).normalize();
    }
}