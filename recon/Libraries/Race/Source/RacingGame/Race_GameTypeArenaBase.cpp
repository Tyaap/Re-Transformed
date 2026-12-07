#include "ArenaObject.inl"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "ArenaCollisionListener.h"

#include "Libraries/Race/Source/RacingGame/Race_GameTypeCaptureChao.h"
#include "RaceHandler.h"
#include "Race_GameTypeArenaBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeRender/Common/SeEntity.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeCore/Common/SePtrBase.h"

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "GameStringHashes.h"
#include <math.h>
#include "Libraries/Navigation/Game/Source/NavPath.h"
#include "Libraries/Navigation/Game/Source/NavAStar.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/Race_GameTypeFree.h"
#include "Libraries/Race/Source/Race_GameTypeRace.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "cFrontEndManager.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "Libraries/Race/Source/NetCollisionManager.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlBody;

namespace
{
	const int kRaceEvent_ArenaPickup = static_cast<int>(HASH_DropAnObject);

	const unsigned int kNearestStart = 3;
	const unsigned int kRayFlags = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Unknown200;
	const float kReached = 1.0f;
	const __declspec(align(16)) float kRayLift[4] = { 0.0f, 0.5f, 0.0f, 0.0f };    // 0x00A34350: the ray starts half a unit up
}

// the point the object is heading for now
SlSimdMath::SlVector4& ArenaNavObject::GetCurrentDest()
{
	return m_next;
}

// 0x0071DE30 (folded on PC with the other empty Race_GameTypeBase-derived destructors: the class has nothing
// of its own to free)
Race_GameTypeArenaBase::~Race_GameTypeArenaBase()
{
}

void ArenaNavObject::SetUseLOSTest(unsigned int use)
{
	m_useLOSTest = use;
	m_lOSTimer = 0;
}

void ArenaObject::ResolveCollision(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	const int type = m_type;
	switch (type)
	{
	case kType_Collect:
		if (racer->m_pRacerStats->m_immuneTime <= 0.0f && racer->IsLocallyControlled())
		{
			RaceHandler::RaceEventInterface(racer->m_index, HASH_CollectAnObject, 0, 0);
		}
		break;
	case kType_Pickup:
		RaceHandler::RaceEventInterface(racer->m_index, kRaceEvent_ArenaPickup, 0, 0);
		break;
	case kType_CollectObject:
		if (racer->m_pRacerStats->m_immuneTime <= 0.0f && racer->IsLocallyControlled())
		{
			RaceHandler::RaceEventInterface(racer->m_index, HASH_CollectAnObject, 0, this);
		}
		break;
	}
}

void ArenaObject::OverridePhantomMatrix(SlSimdMath::SlMatrix4* matrix)
{
	m_matrixOverridden = matrix != 0;
	if (matrix != 0)
	{
		m_phantom.SetWorldTransform(*matrix);
	}
}

// The constructor: no arena objects yet and the mode uses its own nodes.
Race_GameTypeArenaBase::Race_GameTypeArenaBase()
{
	m_nodesOn = 0;
	m_finished = 0;
	m_winCompletesRace = 1;
}

int Race_GameTypeArenaBase::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (m_nodesOn != 0)
	{
		ResetGameNodes();
		return 0;
	}
	m_nodesOn = 1;
	return 1;
}

// CreateCollisionInternal sets the phantom up: its filter (0xFFFF00FF), its name "ArenaObjectCollision", its
// user data (the object), unless the object is active with a collision group (not 0xFFFF) the group mask
// (0x4000) and layer (16) are the defaults; the shape takes mask 0x4000 and layer 16; the phantom's owner is
// the object, it follows the entity's matrix unless that is overridden, and it joins the collision world.
void ArenaObject::CreateCollisionInternal()
{
	m_phantom.m_debugColour = SlColourStatic<SlColourRGBA>::MAGENTA.m_packed;
	memcpy(m_phantom.m_name, "ArenaObjectCollision", 21);
	m_phantom.SetCollisionListener(&m_listener);
	m_phantom.SetCollisionType(CollisionTypes_Arena);
	m_phantom.SetCollisionFlags(CollisionTypes_Racer);
	m_phantom.m_pShape->SetAllShapesCollisionType(CollisionTypes_Arena);
	m_phantom.m_pShape->m_collisionFlags = CollisionTypes_Racer;
	m_phantom.m_pUserData = this;
	if (m_entity.Get() != 0 && m_matrixOverridden == 0)
	{
		m_phantom.SetWorldTransform(m_entity->m_world);
	}
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_phantom);
}

// the phantom follows the entity (unless its matrix is overridden) and looks for racers
void ArenaObject::Update()
{
	const SeInstanceEntityNode* const entity = m_entity.Get();
	if (m_phantom.m_pWorld == 0 || entity == 0)
	{
		return;
	}
	if (m_matrixOverridden == 0)
	{
		SlSimdMath::SlMatrix4 matrix;
		SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
		SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(matrix.row[1]);
		SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(matrix.row[2]);
		SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(matrix.row[3]);
		SlSimdMath::SetW(SlSimdMath::SlVec(entity->m_world.row[3]), SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 1.0f)).Store(matrix.row[3]);
		m_phantom.SetWorldTransform(matrix);
	}
	m_phantom.InternalCheckPairs(1);
}

void ArenaObject::SetCollisionEnabled(unsigned int enabled)
{
	SlCollisionWorld* const world = &SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world;
	if (enabled != 0)
	{
		world->Add(&m_phantom);
		return;
	}
	world->Remove(&m_phantom);
}

// a racer's body touched the object
void ArenaCollisionListener::OnAddResult(const SlCollisionResultInfo& result)
{
	ArenaObject* const object = m_pObject;
	if (object == 0)
	{
		return;
	}
	const SlCollisionObject* collider = 0;
	if ((result.m_pShapeA->m_collisionType & CollisionTypes_Racer) != 0)
	{
		collider = result.m_pObjectA;
	}
	else if ((result.m_pShapeB->m_collisionType & CollisionTypes_Racer) != 0)
	{
		collider = result.m_pObjectB;
	}
	Racer* racer = 0;
	if (collider != 0)
	{
		const SlBody* const body = collider->GetAsPhysicsBody();
		if (body != 0)
		{
			racer = RaceHandler::GetCarWithPhysicsBody(body);
		}
	}
	object->ResolveCollision(racer);
}

void ArenaNavObject::CalculateRoute(SlSimdMath::SlVector4& from, SlSimdMath::SlVector4& to)
{
	m_goal = to;
	m_hasRoute = 0;
	// reached through a reference: the nearest-node queries stay virtual
	NavigablePathInstance& navPath = NavigablePathInstance::s_NavPath;
	if (navPath.m_pPath != 0)
	{
		const unsigned int start = navPath.GetNearestNode(from, kNearestStart);
		const unsigned int end = navPath.GetNearestNode(to, 0xFFFFFFFF);
		m_path.DestroyAll();
		if (start == 0 || end == 0)
		{
			return;
		}
		AStar::GeneratePath(start, end, navPath, m_path, 0xFFFFFFFF, &AStar::GetCostDefault);
		if (m_path.GetSize() > 0)
		{
			m_hasRoute = 1;
			m_index = 0;
			m_next = navPath.GetNodePos(0);
		}
	}
	else
	{
		m_next = m_goal;
	}
}

// the route runs to the racer's position; the speed is kept
void ArenaNavObject::SetTarget(Racer* racer, SlSimdMath::SlVector4& from, float speed)
{
	SlSimdMath::SlVector4 position(racer->GetPhysPosition());
	CalculateRoute(from, position);
	m_speedCurrent = speed;
	m_pTarget = racer;
	m_speed = speed;
	m_hasTarget = 1;
}

// CreateCollision: a sphere trigger shape of the given radius becomes the phantom's shape, then
// the phantom is set up.
void ArenaObject::CreateCollision(float radius)
{
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(SlCollShapeSphere), 0x10);
	SlCollShapeSphere* const shape = new (memory) SlCollShapeSphere();
	shape->m_radius = radius;
	m_phantom.SetShape(shape);
	CreateCollisionInternal();
}

// No route and no target yet; the line of sight ray joins the collision world.
ArenaNavObject::ArenaNavObject()
{
	m_path.m_count = 0;
	m_hasRoute = 0;
	m_useLOSTest = 0;
	m_lOSTimer = 0;
	m_goalSeen = 0;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
}

// The navigation's destructor: its line of sight ray leaves the collision world and is
// destroyed; then its route points (m_path) go.

ArenaNavObject::~ArenaNavObject()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
}

void ArenaNavObject::Update(SlSimdMath::SlVector4& position, float dt)
{
	if (m_hasTarget != 0 && m_pTarget != 0 && m_speedCurrent != -1.0f)
	{
		m_speed = m_speed - dt;
		if (m_speed <= 0.0f)
		{
			SetTarget(m_pTarget, position, m_speedCurrent);
		}
	}
	const float* const p = &position.X();
	if (NavigablePathInstance::s_NavPath.m_pPath != 0)
	{
		const unsigned int node = m_path[m_index];
		const SlSimdMath::SlVector4 nodePosition = NavigablePathInstance::s_NavPath.GetNodePos(node);
		const float radius = NavigablePathInstance::s_NavPath.GetNodeRadius(node);
		m_next = nodePosition;
		const SlSimdMath::SlVec toNode = SlSimdMath::SlVec(&nodePosition.X()) - SlSimdMath::SlVec(p);
		const float gap = SlSimdMath::Sqrt(SlSimdMath::Dot3(toNode, toNode)).X() - radius;
		if (!(gap < 0.0f))
		{
			return;
		}
		++m_index;
		if (m_index < m_path.GetSize())
		{
			return;
		}
		m_path.DestroyAll();
		m_index = 0;
		m_hasRoute = 0;
		m_next = m_goal;
		return;
	}
	if (m_useLOSTest == 0)
	{
		m_next = m_goal;
		return;
	}
	SlSimdMath::SlVector4 direction;
	(SlSimdMath::SlVec(m_goal) - SlSimdMath::SlVec(p)).Store(direction);
	SlSimdMath::SlVector4 from;
	(SlSimdMath::ConstantAt(kRayLift) + SlSimdMath::SlVec(p)).Store(from);
	if (m_ray.RayCast(from, direction, kRayFlags, 0, 0, 0.0f, 0xFFFFFFFF) == 0)
	{
		const SlSimdMath::SlVec goal(m_goal);
		goal.Store(m_lastSeen);
		goal.Store(m_next);
		m_lOSTimer = 1;
		m_goalSeen = 1;
		const SlSimdMath::SlVec toGoal = goal - SlSimdMath::SlVec(p);
		if (SlSimdMath::Sqrt(SlSimdMath::Dot3(toGoal, toGoal)).X() < kReached)
		{
			SetTarget(m_pTarget, position, -1.0f);
		}
		return;
	}
	if (m_lOSTimer != 0)
	{
		const SlSimdMath::SlVec seen(m_lastSeen);
		seen.Store(m_next);
		m_goalSeen = 1;
		const SlSimdMath::SlVec toLastSeen = seen - SlSimdMath::SlVec(p);
		if (SlSimdMath::Sqrt(SlSimdMath::Dot3(toLastSeen, toLastSeen)).X() < kReached)
		{
			m_lOSTimer = 0;
		}
		return;
	}
	m_next = position;
	m_goalSeen = 0;
}

// the entity leaves the graph and the phantom leaves the collision world
void ArenaObject::Destroy()
{
	if (m_entity.Get() != 0)
	{
		m_entity->RemoveFromGraph(1);
		m_entity = static_cast<SeInstanceEntityNode*>(0);
	}
	SlCollisionWorld* const world = &SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world;
	m_phantom.SetCollisionListener(0);
	world->Remove(&m_phantom);
}

// An arena object (0x1A0 bytes) is made empty: no entity, its collision listener and phantom, no spawn indices
// (-1), the phantom matrix not overridden; the words cleared. The destructor undoes Destroy's work again (the
// entity leaves the graph, the phantom leaves the collision world, each twice), the network
// forgets the listener, and the members go.

ArenaObject::ArenaObject()
{
	m_spawnA = -1;
	m_spawnC = -1;
	m_spawnB = -1;
	m_matrixOverridden = 0;
	m_unknown194 = 0;
	m_entity = static_cast<SeInstanceEntityNode*>(0);
	m_pMode = 0;
	m_transformBit = 0;
}

ArenaObject::~ArenaObject()
{
	Destroy();
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_phantom);
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager
			.RemoveCollidablePhantom(NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER, &m_listener, 0);
	}
}

// Create: the old entity leaves the graph and the phantom the collision world; the object keeps
// its mode, type and transform bit, and with an entity takes it: the bit becomes the entity's
// first transform flag and the entity is placed (world and local, identity rotation) at the
// position. The spawn index is kept with no second index and a cleared third.

void ArenaObject::Create(Race_GameTypeBase* mode, SePtr<SeInstanceEntityNode > entity, SlSimdMath::SlVector4& position, int spawn,
	int type, unsigned int transformBit)
{
	if (m_entity.Get() != 0)
	{
		m_entity->RemoveFromGraph(1);
		m_entity = static_cast<SeInstanceEntityNode*>(0);
	}
	SlCollisionWorld* const world = &SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world;
	m_phantom.SetCollisionListener(0);
	world->Remove(&m_phantom);
	m_transformBit = transformBit;
	m_type = type;
	m_listener.m_pObject = this;
	m_pMode = mode;
	if (entity.Get() == 0)
	{
		return;
	}
	m_entity = entity;
	SeInstanceEntityNode* node = m_entity.Get();
	node->m_bInheritTransforms = m_transformBit;
	const SlSimdMath::SlMatN matrix(SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f), SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f),
		SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f), SlSimdMath::SlVec(position));
	node = m_entity.Get();
	matrix.Store(node->m_world);
	node->SignalDirty();
	node = m_entity.Get();
	matrix.Store(node->m_local);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
	}
	m_spawnA = spawn;
	m_spawnC = 0;
	m_spawnB = -1;
}
