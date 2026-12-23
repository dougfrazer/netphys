#include "test.h"

#include <chrono>
#include <thread>
#include "platform.h"
#include "physics.h"
#include "lib.h"
#include "simplex.h"
#include "engine_object.h"

struct SceneObject
{
	EngineObject* m_engineObject = nullptr;
	vector4 m_color;
};

static SceneObject s_circles[2];

static SceneObject s_board;
static SceneObject s_walls[4];

static bool s_run = false;
static bool s_tickOnce = false;

static void HandleInput(float dt)
{
	Platform_BasicCameraInput(dt);

	if (Platform_InputIsDown('T'))
	{
		s_tickOnce = true;
	}

	if (Platform_InputIsDown('P'))
	{
		s_run = true;
	}
}

static void Update(float dt)
{
	HandleInput(dt);

	if (s_run || s_tickOnce)
	{
		Physics_Update(dt);
	}

	s_tickOnce = false;
}

static void DrawObject(const SceneObject& object, DrawType drawType, bool transparent)
{
	matrix4 m = object.m_engineObject->m_physics.GetTransform();
	m.transpose();
	DrawParams p;
	p.drawType = drawType;
	p.color = object.m_color;
	p.transparent = transparent;
	object.m_engineObject->m_renderMesh->Draw(m, &p);
}

static void Draw()
{
	for (const SceneObject& circle : s_circles)
	{
		DrawObject(circle, DrawType_WireFrame, false);
	}

	DrawObject(s_board, DrawType_Triangles, false);

	for (const SceneObject& wall : s_walls)
	{
		DrawObject(wall, DrawType_Triangles, true);
	}
}

static void CreateCircle(SceneObject& circle, const vector3& position, const vector3& velocity, const vector4& color)
{
	circle.m_color = color;
	constexpr float CIRCLE_SIZE = 5.0f;
	RenderMesh* renderMesh = new RenderMesh();
	renderMesh->CreateSphere(CIRCLE_SIZE);

	StaticPhysicsData physData;
	physData.m_gravity = { 0.0f,-9.8f, 0.0f };
	physData.m_initialPosition = position;
	physData.m_initialRotation = { 0.0f, 20.0f, 0.0f };
	physData.m_initialVelocity = velocity;
	physData.m_mass = 10.0f;
	physData.m_elasticity = 0.4f;
	physData.m_staticFrictionCoeff = 0.4f;
	physData.m_dynamicFrictionCoeff = 0.3f;
	physData.m_rollingFrictionCoeff = 0.1f;
	physData.m_momentOfInertia = 0.4f * physData.m_mass * CIRCLE_SIZE * CIRCLE_SIZE;
	physData.m_inertiaTensor = matrix3(physData.m_momentOfInertia, 0.0f, 0.0f,
		0.0f, physData.m_momentOfInertia, 0.0f,
		0.0f, 0.0f, physData.m_momentOfInertia);
	physData.m_inverseInertiaTensor = physData.m_inertiaTensor.inv();
	physData.m_collisionResponseType = COLLISION_RESPONSE_IMPULSE;
	circle.m_engineObject = new EngineObject(new SpherePhysicsShape(CIRCLE_SIZE), physData, renderMesh);
}

static void CreateStaticBox(SceneObject& box, const vector3& position, float width, float depth, float height, float staticFriction, float dynamicFriction, float rollingFriction, const vector4& color)
{
	box.m_color = color;
	RenderMesh* renderMesh = new RenderMesh();
	renderMesh->CreateBox(width, depth, height);

	StaticPhysicsData physData;
	physData.m_elasticity = 0.0f;
	physData.m_staticFrictionCoeff = staticFriction;
	physData.m_dynamicFrictionCoeff = dynamicFriction;
	physData.m_rollingFrictionCoeff = rollingFriction;
	physData.m_gravity = { 0.0f,0.0f,0.0f };
	physData.m_collisionResponseType = COLLISION_RESPONSE_NONE;
	physData.m_initialPosition = position;

	box.m_engineObject = new EngineObject(new BoxPhysicsShape(width, depth, height), physData, renderMesh);
}

static void CreateWalls()
{
	const vector4 color = { 0.3f, 0.5f, 1.0f, 0.5f };
	constexpr float WALL_STATIC_FRICTION = 0.3f;
	constexpr float WALL_DYNAMIC_FRICTION = 0.2f;
	constexpr float WALL_ROLLING_FRICTION = 0.1f;
	CreateStaticBox(s_walls[0], { 0.0f, 10.0f, -26.0f }, 50.0f, 2.0f, 20.0f, WALL_STATIC_FRICTION, WALL_DYNAMIC_FRICTION, WALL_ROLLING_FRICTION, color);
	CreateStaticBox(s_walls[1], { 0.0f, 10.0f, 26.0f }, 50.0f, 2.0f, 20.0f, WALL_STATIC_FRICTION, WALL_DYNAMIC_FRICTION, WALL_ROLLING_FRICTION, color);
	CreateStaticBox(s_walls[2], { -26.0f, 10.0f, 0.0f }, 2.0f, 54.0f, 20.0f, WALL_STATIC_FRICTION, WALL_DYNAMIC_FRICTION, WALL_ROLLING_FRICTION, color);
	CreateStaticBox(s_walls[3], { 26.0f, 10.0f, 0.0f }, 2.0f, 54.0f, 20.0f, WALL_STATIC_FRICTION, WALL_DYNAMIC_FRICTION, WALL_ROLLING_FRICTION, color);
}

void TestPhysics()
{
	CreateCircle(s_circles[0], { 0.0f, 20.0f, -12.0f }, { 0.0f, 0.0f, 10.0f }, { 0.0f, 1.0f, 0.0f, 0.5f });
	CreateCircle(s_circles[1], { 1.0f, 20.0f, 12.0f }, { 0.0f, 0.0f, -10.0f }, { 1.0f, 1.0f, 0.0f, 0.5f });
	constexpr float FLOOR_STATIC_FRICTION = 0.5f;
	constexpr float FLOOR_DYNAMIC_FRICTION = 0.4f;
	constexpr float FLOOR_ROLLING_FRICTION = 0.1f;
	CreateStaticBox(s_board, { 0.0f, -1.0f, 0.0f }, 50.0f, 50.0f, 2.0f, FLOOR_STATIC_FRICTION, FLOOR_DYNAMIC_FRICTION, FLOOR_ROLLING_FRICTION, { 1.0f, 0.0f, 0.0f, 0.5f });
	CreateWalls();

	PlatformParams p;
	p.windowPos[0] = 100;
	p.windowPos[1] = 100;
	p.windowSize[0] = 640;
	p.windowSize[1] = 640;
	p.updateCallback = Update;
	p.drawCallback = Draw;
	Platform_Run(p);
}