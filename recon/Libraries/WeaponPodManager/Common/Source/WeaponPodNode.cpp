#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "PickupBehaviour_AllStarMedal.h"
#include "WeaponPodNode.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "GenHashTable_WeaponPodHashes.h"
#include "Libraries/Race/Source/NetCollisionManager.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ItemAllocationTypes.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SlCore/Common/SlStringT.h"
#include "SeParticle/Common/SeParticleCloner.h"
#include "WeaponPodManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeRender/Common/SeEntity.h"
#include "SeRender/Common/SeLight.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/RacingGame/AllStarCoinManager.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "PickupBehaviour.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/RaceDirector.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "Libraries/Race/Source/World.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlCore/Common/SlDebug.h"
#include "SlPhysics/Common/Camera/SlSharedFloats.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <string.h>
#include <new>
#include <math.h>

class SeMenu;

namespace
{
	const unsigned int kPickupMask_All = 0x3F;

	static const SlSimdConst::Vec4 kPodVector190Default = { { 1.0f, 1.0f, 0.5f, 0.0f } };

	const unsigned int kCollisionFlags_Pickup = CollisionTypes_Racer | CollisionTypes_Magnet;

	// Guessed: the names.
	enum
	{
		kWaypointFlag_Plane = Siff::NavData::NavRacingLine::eLineFlag_Plane,
		kWaypointFlag_Boat = Siff::NavData::NavRacingLine::eLineFlag_Boat
	};
}

// the weapon name table
static const ItemAllocWeaponName WeaponAllocTypes[50] = {
	{ "Empty", HASH_WeaponPod_Empty, -1, 1 },
	{ "DefaultRandom", HASH_WeaponPod_DefaultRandom, -1, 1 },
	{ "Homing_Land", HASH_WeaponPod_Rocket, 0, 1 },
	{ "Homing_Water", HASH_WeaponPod_Torpedo, 4, 1 },
	{ "Homing_Air", HASH_WeaponPod_Rocket, 0, 1 },
	{ "Boost_Land", HASH_WeaponPod_Boost, 22, 1 },
	{ "Boost_Water", HASH_WeaponPod_Boost, 22, 1 },
	{ "Boost_Air", HASH_WeaponPod_Boost, 22, 1 },
	{ "Boost_x2_Land", HASH_WeaponPod_Boost, 22, 2 },
	{ "Boost_x2_Water", HASH_WeaponPod_Boost, 22, 2 },
	{ "Boost_x2_Air", HASH_WeaponPod_Boost, 22, 2 },
	{ "Blast_Land", HASH_WeaponPod_Blast, 30, 1 },
	{ "Blast_Water", HASH_WeaponPod_Blast, 30, 1 },
	{ "Blast_Air", HASH_WeaponPod_Blast, 30, 1 },
	{ "Cannon_Land", HASH_WeaponPod_NonHomingRocket, 9, 3 },
	{ "Cannon_Water", HASH_WeaponPod_WaterIceCannon, 12, 3 },
	{ "Cannon_Air", HASH_WeaponPod_AirIceCannon, 14, 3 },
	{ "Mine_Land", HASH_WeaponPod_Mine, 24, 1 },
	{ "Mine_Water", HASH_WeaponPod_WaterMine, 24, 1 },
	{ "Mine_Air", HASH_WeaponPod_AirMine, 24, 1 },
	{ "Mine_x2_Land", HASH_WeaponPod_Mine, 24, 2 },
	{ "Mine_x2_Water", HASH_WeaponPod_WaterMine, 24, 2 },
	{ "Mine_x2_Air", HASH_WeaponPod_AirMine, 24, 2 },
	{ "Shield_Land", HASH_WeaponPod_Shield, 23, 1 },
	{ "Shield_Water", HASH_WeaponPod_Shield, 23, 1 },
	{ "Shield_Air", HASH_WeaponPod_Shield, 23, 1 },
	{ "Warp_Land", HASH_WeaponPod_Warp, 32, 1 },
	{ "Warp_Water", HASH_WeaponPod_Warp, 32, 1 },
	{ "Warp_Air", HASH_WeaponPod_Warp, 32, 1 },
	{ "FirstPlace_Land", HASH_WeaponPod_FirstPlaceAttack, 3, 1 },
	{ "FirstPlace_Water", HASH_WeaponPod_FirstPlaceAttack, 3, 1 },
	{ "FirstPlace_Air", HASH_WeaponPod_FirstPlaceAttack, 3, 1 },
	{ "Flippy_Land", HASH_WeaponPod_Flippy, 17, 1 },
	{ "Flippy_Water", HASH_WeaponPod_Flippy, 17, 1 },
	{ "Flippy_Air", HASH_WeaponPod_Flippy, 17, 1 },
	{ "RCVehicle_Land", DESC_WeaponPod_RCVehicle, 36, 1 },
	{ "RCVehicle_Water", DESC_WeaponPod_RCVehicle, 36, 1 },
	{ "RCVehicle_Air", DESC_WeaponPod_RCVehicle, 36, 1 },
	{ "RCVehicle_x2_Land", DESC_WeaponPod_RCVehicle, 36, 2 },
	{ "RCVehicle_x2_Water", DESC_WeaponPod_RCVehicle, 36, 2 },
	{ "RCVehicle_x2_Air", DESC_WeaponPod_RCVehicle, 36, 2 },
	{ "SuperGlove_Land", HASH_WeaponPod_SuperGlove, 38, 1 },
	{ "SuperGlove_Water", HASH_WeaponPod_SuperGlove, 38, 1 },
	{ "SuperGlove_Air", HASH_WeaponPod_SuperGlove, 38, 1 },
	{ "Firework_Land", HASH_WeaponPod_Firework, 26, 1 },
	{ "Firework_Water", HASH_WeaponPod_Firework, 26, 1 },
	{ "Firework_Air", HASH_WeaponPod_Firework, 26, 1 },
	{ "AllStarMedal", HASH_WeaponPod_AllStarMedal, -1, 1 },
	{ "Pursuit", HASH_WeaponPod_Pursuit, 39, 2 },
	{ "Time", HASH_WeaponPod_Time, 37, 1 }
};  // 0x00A613F0

SeManagerBase* WeaponPodDefinitionNode::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int WeaponPodDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WeaponPodDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WeaponPodDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* WeaponPodInstanceNode::GetSE_RTTI() const
{
	return &WeaponPodInstanceNode::m_SE_RTTI;
}

SE_RTTI* WeaponPodInstanceNode::GetSE_RTTIPtr() const
{
	return &WeaponPodInstanceNode::m_SE_RTTI;
}

SeManagerBase* WeaponPodInstanceNode::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int WeaponPodInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WeaponPodInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WeaponPodInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void WeaponPodDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Box_Width", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_boxWidth, 1, -1, -1, 0);
	attributes->AddChild("Box_Height", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_boxHeight, 1, -1, -1, 0);
	attributes->AddChild("Box_Depth", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_boxDepth, 1, -1, -1, 0);
	attributes->AddChild("Model_Offset", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_modelOffset, 1, -1, -1, 0);
	attributes->AddChild("RespawnTime", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_respawnTime, 1, -1, -1, 0);
	attributes->AddChild("SendChildMessages", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_sendChildMessages, 1, -1, -1, 0);
}

// The pod's state. Members: its node flags (bit 1 collectable), its type hash, it is a super weapon
// pod, its state (0 off, 1 waiting, 2 attracted), the phantom box's half size, the box shape, the respawn
// time, the phantom, respawning, its racing line tracker (its segment), the racer attracting it, the
// pickup behaviour.
// The world update only shows or hides the pod outside the network game (SeApp) or with GameManager's field set.

char* PickupBehaviour_SuperWeaponPod::GetIdleAnimName() const
{
	return const_cast<char*>("se_anim_stream_pickup_special|idle01");
}

char* PickupBehaviour_SuperWeaponPod::GetHitAnimName() const
{
	return const_cast<char*>("se_anim_stream_pickup_special|hit01");
}

// the phantom follows the node and the box takes the half size
void WeaponPodInstanceNode::UpdatePhantomPosition()
{
	SlCollisionPhantom* const phantom = m_pPhantom;
	if (phantom == 0 || phantom->m_pWorld == 0)
	{
		return;
	}
	phantom->SetWorldTransform(m_world);
	SlCollShapeBox* const box = m_pBox;
	if (box == 0)
	{
		return;
	}
	box->SetHalfExtents(m_halfSize);
}

void WeaponPodInstanceNode::DoPhantomCheck()
{
	SlCollisionPhantom* const phantom = m_pPhantom;
	if (phantom != 0 && phantom->m_pWorld != 0)
	{
		phantom->InternalCheckPairs(1);
	}
}

void WeaponPodInstanceNode::UpdateRespawnTimer(float dt)
{
	m_respawning = 1;
	DoPhantomCheck();
	if (m_respawning != 0)
	{
		m_respawnTime = dt + m_respawnTime;
	}
}

void WeaponPodInstanceNode::OnUpdateWorldTransform()
{
	UpdatePhantomPosition();
	SeInstanceTransformNode::OnUpdateWorldTransform();
}

// a waiting pod starts moving towards the racer (and stops being collectable)
void WeaponPodInstanceNode::OnBeginAttract(Racer* racer)
{
	if (m_state != WeaponPodState_Waiting)
	{
		return;
	}
	m_pAttractRacer = racer;
	m_bInheritTransforms = 0;
	m_state = WeaponPodState_Attracted;
}

void WeaponPodInstanceNode::OnEndAttract()
{
	Racer* const racer = m_pAttractRacer;
	if (m_state == WeaponPodState_Attracted && racer != 0)
	{
		OnCollision(*racer);
		m_pAttractRacer = 0;
	}
}

// the pod waits to be picked up: shown again and its tracker running
void WeaponPodInstanceNode::OnActivateUpdate()
{
	m_state = WeaponPodState_Off;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 || static_cast<int>(GameManager::ms_pSE_RTTI_SINGLETON->m_racingFlags) != 0)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	if (m_pTracker != 0)
	{
		m_pTracker->m_navObjectInfo.m_flags &= ~NavObjectInfo::kFlag_Inactive;
		m_pTracker->m_navObjectInfo.m_type = m_navObjectType;
	}
}

void WeaponPodInstanceNode::OnDeactivateUpdate()
{
	m_state = WeaponPodState_Off;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 || static_cast<int>(GameManager::ms_pSE_RTTI_SINGLETON->m_racingFlags) != 0)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	if (m_pTracker != 0)
	{
		m_pTracker->m_navObjectInfo.m_flags |= NavObjectInfo::kFlag_Inactive;
		m_pTracker->m_navObjectInfo.m_type = -1;
	}
}

int WeaponPodInstanceNode::IsMagnetic() const
{
	const PickupBehaviour* const pickup = m_pBehaviour;
	if (pickup != 0)
	{
		if (pickup->IsMagnetic() != 0)
		{
			return 1;
		}
	}
	return 0;
}

int WeaponPodInstanceNode::IsAllStarCoin() const
{
	return m_typeHash == HASH_WeaponPod_AllStarMedal;
}

// a new type: the old behaviour goes and the new one is made
void WeaponPodInstanceNode::SetWeaponPodHash(unsigned int hash)
{
	m_typeHash = hash;
	if (m_pBehaviour != 0)
	{
		delete m_pBehaviour;
		m_pBehaviour = 0;
	}
	InitialisePickupBehaviour();
}

int WeaponPodInstanceNode::IsSuperWeaponPod() const
{
	return m_superPod != 0;
}

void WeaponPodInstanceNode::SetBoxSize(const SlSimdMath::SlVector4& size)
{
	(SlSimdMath::SlVec(size) * SlSimdMath::SlVec(0.5f, 0.5f, 0.5f, 0.0f)).Store(m_halfSize);
}

void WeaponPodInstanceNode::Enable()
{
	m_state = WeaponPodState_Waiting;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 || static_cast<int>(GameManager::ms_pSE_RTTI_SINGLETON->m_racingFlags) != 0)
	{
		ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	}
}

void WeaponPodInstanceNode::Disable()
{
	m_state = WeaponPodState_Off;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 || static_cast<int>(GameManager::ms_pSE_RTTI_SINGLETON->m_racingFlags) != 0)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
}

// a body that belongs to a racer hits the pod
void WeaponPodCollisionListener::OnAddResult(const SlCollisionResultInfo& result)
{
	const SlCollisionObject* const first = result.m_pObjectA;
	const SlBody* const bodyA = first->GetAsPhysicsBody();
	const SlCollisionObject* const second = result.m_pObjectB;
	const SlBody* const bodyB = second->GetAsPhysicsBody();
	const SlBody* body = 0;
	if (bodyA != 0 && (bodyA->m_pShape->m_collisionType & CollisionTypes_Racer) != 0)
	{
		body = bodyA;
	}
	else if (bodyB != 0 && (bodyB->m_pShape->m_collisionType & CollisionTypes_Racer) != 0)
	{
		body = bodyB;
	}
	if (body != 0)
	{
		m_pPod->ResolveCollision(body);
	}
}

WeaponPodDefinitionNode::~WeaponPodDefinitionNode()
{
}

SePtr<SeInstanceNode> WeaponPodDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<WeaponPodInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<WeaponPodInstanceNode>(this, ownName,
			m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

void WeaponPodInstanceNode::BeginAttract(Racer* racer)
{
	PickupBehaviour* const behaviour = m_pBehaviour;
	if (behaviour != 0 && behaviour->IsMagnetic() != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.SendNetMessage_BeginWeaponPodAttract(&m_listener, racer);
	}
}

void WeaponPodInstanceNode::UpdateAttract(const SlSimdMath::SlMatrix4& matrix)
{
	PickupBehaviour* const behaviour = m_pBehaviour;
	if (behaviour == 0 || behaviour->IsMagnetic() == 0 || m_state != WeaponPodState_Attracted)
	{
		return;
	}
	SlSimdMath::CopyMatrix(m_local, matrix);
	LocalMatrixChanged();
}

void WeaponPodInstanceNode::EndAttract()
{
	PickupBehaviour* const behaviour = m_pBehaviour;
	if (behaviour != 0 && behaviour->IsMagnetic() != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.SendNetMessage_EndWeaponPodAttract(&m_listener);
	}
}

// Reset: no respawn timer (-1), full size, no attracted racer or pick-up callback, the pick-up
// mask 0x3F, off (state 0), and hidden when the world update may change it.
int WeaponPodInstanceNode::OnReset()
{
	m_respawnTime = -1.0f;
	m_pAttractRacer = 0;
	m_activateDelay = 1.0f;
	m_pPickupCallback = 0;
	m_pPickedUpCallback = 0;
	m_respawning = 1;
	m_pickupMask = kPickupMask_All;
	m_state = WeaponPodState_Off;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 || static_cast<int>(GameManager::ms_pSE_RTTI_SINGLETON->m_racingFlags) != 0)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	return 1;
}

// Deletion: the phantom leaves its collision world (waiting until the world lets go of it) and is deleted; the
// light column particles leave the graph.
int WeaponPodInstanceNode::OnScheduledForDeletion()
{
	SlCollisionPhantom* const phantom = m_pPhantom;
	if (phantom != 0 && phantom->m_pWorld != 0)
	{
		phantom->m_pWorld->Remove(phantom);
		while (m_pPhantom->m_pWorld != 0)
		{
			SwitchToThread();
		}
		delete m_pPhantom;
		m_pPhantom = 0;
	}
	SeInstanceTransformNode* const column = m_lightColumn.Get();
	if (column != 0)
	{
		column->RemoveFromGraph(1);
		m_lightColumn = 0;
	}
	m_pBox = 0;
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

void WeaponPodInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("PodColourRed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_podColourRed, 1, -1, -1, 0);
	attributes->AddChild("PodColourGreen", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_podColourGreen, 1, -1, -1, 0);
	attributes->AddChild("PodColourBlue", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_podColourBlue, 1, -1, -1, 0);
	SeAttribute* const messageHash = attributes->AddChild("MessageHash", SeDataType(0x506, 0, 0x7FFFFFFF), &m_typeHash, 1, -1, -1, 0);
	for (unsigned int i = 0; i < 50; ++i)
	{
		messageHash->AddEnumValue(WeaponAllocTypes[i].m_name, static_cast<int>(WeaponAllocTypes[i].m_hash));
	}
	attributes->AddChild("AllocationCount", SeDataType(kDataType_Int, 0, 0x7FFFFFFF), &m_superPod, 1, -1, -1, 0);
}

// a 1.3 m wide and high, 0.75 m deep box that respawns after three seconds, its model 0.4 m up
WeaponPodDefinitionNode::WeaponPodDefinitionNode()
{
	m_respawnTime = 3.0f;
	m_boxWidth = 1.3f;
	m_sendChildMessages = 0;
	m_boxHeight = 1.3f;
	m_unknownD0 = 0;
	m_boxDepth = g_SlSharedFloat_0_75;
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.4f, 0.0f)).Store(m_modelOffset);
}

// Deleting the pod: its collision phantom leaves the network collision manager (in a network
// game), the attract target is dropped, the racing line tracker leaves its
// waypoint link, spatial group and the global list and is freed, and the pickup behaviour
// is destroyed.
void WeaponPodInstanceNode::OnDelete()
{
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.RemoveCollidablePhantom(
			NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD, &m_listener, 0);
	}
	m_pBox = 0;
	NavRacingLineTracker* const tracker = m_pTracker;
	if (tracker != 0)
	{
		tracker->RemoveTrackerFromWaypointLink();
		tracker->RemoveTrackerFromSpatialGroup();
		tracker->RemoveFromToGlobalList();
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(tracker, 0);
	}
	m_pTracker = 0;
	PickupBehaviour* const behaviour = m_pBehaviour;
	if (behaviour != 0)
	{
		delete behaviour;
	}
	m_pBehaviour = 0;
	SeInstanceNode::OnDelete();
}

// Once resolved: two old pod hashes are mapped to the current one, an allocation count
// beyond 10 is reported and reset to the default (0), the pickup behaviour is made and, for a pod
// with a light column (flag 0x80), its particles are created (whose result is then the answer).
int WeaponPodInstanceNode::OnPostLoadResolve()
{
	const int resolved = SeInstanceTransformNode::OnPostLoadResolve();
	if (resolved == 0)
	{
		return resolved;
	}
	if (m_typeHash == HASH_WeaponPod_Attack || m_typeHash == HASH_WeaponPod_Defence)
	{
		m_typeHash = HASH_WeaponPod_DefaultRandom;
	}
	const unsigned int allocationCount = m_superPod;
	if (allocationCount > 10 && allocationCount != 0)
	{
		SlStringT<char> message;
		message.Sprintf("WeaponPodInstanceNode::OnPostLoadResolve - WARNING - m_allocationCount=%u out of valid range [1,%u]. Using default value instead.\n",
			allocationCount, 10);
		SlDebugPrintfNoLevel(message.AsChar());
		m_superPod = 0;
	}
	InitialisePickupBehaviour();
	if ((m_nodeFlags & SeNodeBaseFlag_FromFile) != 0)
	{
		return CreateLightColumnParticles();
	}
	return resolved;
}

// The light column: cloned once, from the particle system the pickup behaviour names
// (its virtual function), by the pod manager's particle cloner; answers whether there is one now.
int WeaponPodInstanceNode::CreateLightColumnParticles()
{
	PickupBehaviour* const behaviour = m_pBehaviour;
	if (m_lightColumn.Get() != 0 || behaviour == 0)
	{
		return 0;
	}
	SeParticleCloner* const cloner = WeaponPodManager::ms_pSE_RTTI_SINGLETON->m_pParticleCloner;
	if (cloner == 0)
	{
		return 0;
	}
	cloner->Instance(behaviour->GetHighlightParticleHash(), m_lightColumn, static_cast<SeInstanceNode*>(this));
	if (m_lightColumn.Get() == 0)
	{
		return 0;
	}
	// not in the original
	const bool golden = m_superPod != 0 || m_typeHash == HASH_WeaponPod_AllStarMedal;
	SeLight_AddGlow(*m_lightColumn.Get(), g_SlVector4_WAxis, 9.0f, golden ? SlColourf<0, 1, 2, 3>(1.5f, 1.0f, 0.2f, 1.0f) : SlColourf<0, 1, 2, 3>(1.5f, 0.15f, 0.2f, 1.0f));
	return 1;
}

// A body touched the pod: when it is a racer's that may pick the pod up, a pod that is not
// waiting or attracted forgets its hit; otherwise the attract target is
// dropped and, unless the pod's pickup callback refuses, the racer collects it.
void WeaponPodInstanceNode::ResolveCollision(const SlBody* body)
{
	if (body == 0)
	{
		return;
	}
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->GetPhysicsBody() == body)
		{
			if (CanRacerPickMeUp(racer) != 0)
			{
				const WeaponPodState state = m_state;
				if (state != WeaponPodState_Waiting && state != WeaponPodState_Attracted)
				{
					m_respawning = 0;
					return;
				}
				m_pAttractRacer = 0;
				const PickupCallback callback = m_pPickupCallback;
				if (callback == 0 || callback(this, racer) != 0)
				{
					OnCollision(*racer);
				}
			}
			return;
		}
	}
}

// whether any of the model's animation streams is playing
int WeaponPodInstanceNode::IsRunningAnimations()
{
	SePtr<SeGraphNode> model;
	if (m_pFirstChild != 0 && m_pFirstChild->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) && (model = m_pFirstChild.Get(), model.Get() != 0))
	{
		const SePtr<SeNodeBase> animator = model->FindFirstDecendantThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI);
		if (animator.Get() != 0)
		{
			for (const SeGraphNode* stream = static_cast<const SeGraphNode*>(animator.Get())->m_pFirstChild; stream != 0; stream = stream->m_pNextSibling)
			{
				if (stream->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) && static_cast<const SeInstanceAnimationStreamNode*>(stream)->m_playing != 0)
				{
					return 1;
				}
			}
		}
	}
	return 0;
}

void WeaponPodInstanceNode::PlayAnimationByTag(const char* tag, unsigned int value)
{
	SePtr<SeGraphNode> model;
	if (m_pFirstChild != 0 && m_pFirstChild->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) && (model = m_pFirstChild.Get(), model.Get() != 0))
	{
		const SePtr<SeNodeBase> animator = model->FindFirstDecendantThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI);
		if (animator.Get() != 0)
		{
			for (SeGraphNode* node = static_cast<const SeGraphNode*>(animator.Get())->m_pFirstChild; node != 0;
				node = node->m_pNextSibling)
			{
				if (node->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI))
				{
					SeInstanceAnimationStreamNode* const stream = static_cast<SeInstanceAnimationStreamNode*>(node);
					const char* streamTag = stream->m_pTag;
					if (streamTag == 0)
					{
						streamTag = "NoTag";
					}
					if (strcmp(streamTag, tag) == 0)
					{
						stream->m_playLooped = value;
						stream->Play(SeInstanceAnimationStreamNode::PlayType_Forward);
						stream->m_weight = 1.0f;
					}
					else
					{
						stream->Stop();
						stream->m_weight = 0.0f;
					}
				}
			}
		}
	}
}

void WeaponPodInstanceNode::StopAllAnims()
{
	SePtr<SeGraphNode> model;
	if (m_pFirstChild != 0 && m_pFirstChild->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) && (model = m_pFirstChild.Get(), model.Get() != 0))
	{
		const SePtr<SeNodeBase> animator = model->FindFirstDecendantThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI);
		if (animator.Get() != 0)
		{
			for (SeGraphNode* node = static_cast<const SeGraphNode*>(animator.Get())->m_pFirstChild; node != 0;
				node = node->m_pNextSibling)
			{
				if (node->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI))
				{
					SeInstanceAnimationStreamNode* const stream = static_cast<SeInstanceAnimationStreamNode*>(node);
					stream->Stop();
					stream->m_weight = 0.0f;
				}
			}
		}
	}
}

// The pod is picked up: the pickup behaviour gives the racer its reward (told
// whether the pod has an allocation count) and the pod's pickup callback runs; an
// All-Star coin stops its animations and disables itself, any other pod plays the behaviour's hit
// animation; the light column stops rendering and the pod goes to its collected state.
void WeaponPodInstanceNode::OnCollisionNetMessage(Racer* racer, unsigned __int64 time)
{
	PickupBehaviour* const behaviour = m_pBehaviour;
	if (racer != 0 && behaviour != 0)
	{
		behaviour->OnCollect(*racer, static_cast<unsigned int>(time), static_cast<unsigned int>(time >> 32), m_superPod != 0);
		const PickedUpCallback callback = m_pPickedUpCallback;
		if (callback != 0)
		{
			callback(this);
		}
	}
	PickupBehaviour* const pickup = m_pBehaviour;
	if (pickup != 0)
	{
		if (m_typeHash == HASH_WeaponPod_AllStarMedal)
		{
			StopAllAnims();
			Disable();
		}
		else
		{
			PlayAnimationByTag(pickup->GetHitAnimName(), 0);
		}
	}
	SeInstanceTransformNode* const column = m_lightColumn.Get();
	if (column != 0)
	{
		column->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	m_state = WeaponPodState_Collected;
}

WeaponPodCollisionListener::WeaponPodCollisionListener()
{
}

int WeaponPodInstanceNode::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_NoRenderCallback, 0);
	m_pBehaviour = 0;
	m_respawnDelay = 3.0f;
	SlSimdMath::SlVec(kPodVector190Default.f).Store(m_halfSize);
	m_lightColumn = 0;
	OnReset();
	new (&m_listener) WeaponPodCollisionListener();
	#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
	m_pPhantom = new SlCollisionPhantom();
	OnCreate();
	return 1;
}

WeaponPodInstanceNode::WeaponPodInstanceNode()
{
	m_respawnDelay = 3.0f;
	m_typeHash = 0;
	m_superPod = 0;
	m_pPickupCallback = 0;
	m_state = WeaponPodState_Off;
	m_pPickedUpCallback = 0;
	SlSimdMath::SlVec(kPodVector190Default.f).Store(m_halfSize);
	m_respawnTime = -1.0f;
	m_activateDelay = 1.0f;
	m_respawning = 1;
	m_navObjectType = eNavObjectType_None;
	m_podColourRed = 0.0f;
	m_podColourGreen = 0.0f;
	m_podColourBlue = 0.0f;
	m_unknown16C = 0;
	new (&m_listener) WeaponPodCollisionListener();
	m_pPhantom = new (16) SlCollisionPhantom();
	m_pickupMask = kPickupMask_All;
}

// The destructor: the pod forgets its definition
// and its collected racer, its collision listener goes back to the base
// and the light column is let go.
WeaponPodInstanceNode::~WeaponPodInstanceNode()
{
	m_pBox = 0;
	m_pTracker = 0;
}

void WeaponPodInstanceNode::InitialisePickupBehaviour()
{
	if (m_pBehaviour != 0 || m_typeHash == 0)
	{
		return;
	}
	if (m_typeHash == HASH_WeaponPod_AllStarMedal)
	{
		m_pBehaviour = new PickupBehaviour_AllStarMedal(this);
		m_respawnDelay = AllStarCoinManager::m_setup.m_staticCoinRespawnTime;
		return;
	}
	PickupBehaviour* behaviour;
	if (m_superPod != 0)
	{
		behaviour = new (kMemAlloc) PickupBehaviour_SuperWeaponPod(this);
	}
	else
	{
		behaviour = new (kMemAlloc) PickupBehaviour_WeaponPod(this);
	}
	m_pBehaviour = behaviour;
}

// The pod is collected: the behaviour chooses the weapon, the others are told. A local human's
// first pods show the tutorials, the one about the weapon just given coming after the first three.
void WeaponPodInstanceNode::OnCollision(Racer& racer)
{
	enum
	{
		kWeapon_None = 21
	};
	if (racer.IsRemotePlayer())
	{
		return;
	}
	if ((racer.m_statusController.m_activeStatusMask & status_Ghost) != 0)
	{
		return;
	}
	unsigned int weapon = 0xFFFFFFFFu;
	unsigned int chosen = 0;
	Inventory* const inventory = static_cast<Inventory*>(racer.m_services.GetService(ServiceHash_INVENTORY));
	if (inventory->GetWeaponAutoStockedInSlot(0) != 0)
	{
		inventory->RemoveWeapon(0);
	}
	m_pBehaviour->OnCollision(racer, m_typeHash, weapon, chosen);
	if (m_superPod != 0)
	{
		chosen = m_superPod;
	}
	RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.SendNetMessage_WeaponPodRacerCollision(&m_listener, &racer, weapon, chosen);
	if (RaceHandler::m_eRaceType != eRaceType_Arena)
	{
		::MessageManager::Send(MSG_HIT_WEAPONPOD, 0, &RaceHandler::m_RaceDirector.m_weaponManagers[racer.m_index], 0, 1);
	}
	if (racer.m_control == EControlType_AI || racer.m_control == EControlType_RemoteAI || m_typeHash == HASH_WeaponPod_AllStarMedal)
	{
		return;
	}
	if (!RaceHandler::GetIsFinished(racer.m_index) && (racer.m_statusController.m_activeStatusMask & status_Ghost) == 0 && racer.m_pUser != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer.m_pUser, "Item Hog", 1, 0);
	}
	if (RaceHandler::m_eRaceType == eRaceType_Arena || inventory->GetWeaponInSlot(0) == kWeapon_None)
	{
		return;
	}
	::User* const user = racer.m_pUser;
	if (user == 0 || inventory->m_hudEnabled == 0 || user->m_tutorialShown != -1)
	{
		return;
	}
	if (user->HasPassedTutorial(1) == 0)
	{
		user->ActivateTutorial(1, 6.0f, 0);
		return;
	}
	if (racer.m_pUser->HasPassedTutorial(3) == 0)
	{
		return;
	}
	int tutorial;
	switch (weapon)
	{
	case kWPN_1ST_PLACE_ATTACK_PROJECTILE:
		tutorial = 9;
		break;
	case kWPN_NON_HOMING_ROCKET:
	case kWPN_WATER_ICE_CANNON:
	case kWPN_AIR_ICE_CANNON:
		tutorial = 6;
		break;
	case kWPN_FLIPPY:
		tutorial = 8;
		break;
	case kWPN_BOOST:
		tutorial = 4;
		break;
	case kWPN_SHIELD:
		tutorial = 10;
		break;
	case kWPN_MINE:
		tutorial = 11;
		break;
	case kWPN_FIREWORK:
		tutorial = 12;
		break;
	case kWPN_BLAST:
		tutorial = 5;
		break;
	case KWPN_RC_HOMING_MISSILE:
		tutorial = 7;
		break;
	default:
		return;
	}
	if (racer.m_pUser != 0 && racer.m_pUser->HasPassedTutorial(static_cast<unsigned char>(tutorial)) == 0)
	{
		racer.m_pUser->ActivateTutorial(tutorial, 6.0f, 0);
	}
}

// A racer that is out of action cannot pick the pod up, and neither can one whose window does not
// draw the pod's entity.
int WeaponPodInstanceNode::CanRacerPickMeUp(Racer* racer)
{
	if ((racer->m_statusController.m_activeStatusMask & (status_Ghost | status_Eliminated)) != 0)
	{
		return 0;
	}
	SePtr<SeWindowNode> window;
	if (RaceHandler::m_pWorld == 0)
	{
		return 1;
	}
	window = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer);
	const SePtr<SeGraphNode> entity = SeGraphNode_FindFirstEntityChild(this);
	if (window.Get() != 0 && entity.Get() != 0)
	{
		const SlSceneRef<SlSceneObject> data = entity.Get()->GetSlSceneObject();
		const SlSceneEntity* const sceneEntity = static_cast<SlSceneEntity*>(data.Get());
		const unsigned int mask = sceneEntity != 0 ? sceneEntity->m_drawFlags & SlSceneLayer_Views : SlSceneLayer_Views;
		return (window.Get()->m_renderMask & mask) != 0;
	}
	// the tracker's segment type against the racer's drive mode: every answer is yes
	if (m_pTracker != 0)
	{
		switch (racer->m_driveMode)
		{
		case eDriveMode_Plane:
			if (m_pTracker->m_navObjectInfo.m_type == eNavObjectType_PlanePod)
			{
				return 1;
			}
			// fall through
		case eDriveMode_Boat:
			if (m_pTracker->m_navObjectInfo.m_type == eNavObjectType_BoatPod)
			{
				return 1;
			}
			// fall through
		case eDriveMode_Car:
			if (m_pTracker->m_navObjectInfo.m_type == eNavObjectType_CarPod)
			{
				return 1;
			}
			break;
		}
	}
	return 1;
}

int WeaponPodInstanceNode::OnCreate()
{
	using namespace SlSimdMath;
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		const WeaponPodDefinitionNode* const definition = static_cast<WeaponPodDefinitionNode*>(m_pDefinition.Get());
		if (definition != 0)
		{
			ClearW(SlVec(definition->m_boxWidth, definition->m_boxHeight, definition->m_boxDepth, 0.0f)).Store(m_halfSize);
			m_respawnDelay = definition->m_respawnTime;
		}
	}
	SlCollShapeBox* const box = SlCollShapeBox::CreateBox(m_halfSize);
	m_pBox = box;
	if (m_pPhantom == 0)
	{
		return 0;
	}
	m_pPhantom->m_debugColour = SlColourStatic<SlColourRGBA>::MAGENTA.m_packed;
	memcpy(m_pPhantom->m_name, "Weapon Pod Collision", 20);
	m_pPhantom->m_name[20] = 0;
	m_pPhantom->SetShape(m_pBox);
	m_listener.m_pPod = this;
	m_pPhantom->SetCollisionListener(&m_listener);
	m_pPhantom->m_pUserData = this;
	SlCollisionWorld& world = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world;
	m_pPhantom->SetCollisionType(CollisionTypes_Pickup);
	m_pPhantom->SetCollisionFlags(kCollisionFlags_Pickup);
	m_pPhantom->m_pShape->SetAllShapesCollisionType(CollisionTypes_Pickup);
	m_pPhantom->m_pShape->m_collisionFlags = kCollisionFlags_Pickup;
	m_pPhantom->SetWorldTransform(m_world);
	if (m_pPhantom != 0)
	{
		world.Add(m_pPhantom);
	}
	Disable();
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.AddCollidablePhantom(
			NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD, &m_listener, 0, 0, NetCollidable::kInvalidUID, m_uid);
	}
	m_pTracker = new (16) NavRacingLineTracker();
	return 1;
}

// once the pod's activation delay has run out (outside the tools or while racing, the
// node loaded and defined). Off: when its respawn time is up (or was never started) it comes back
// (its pickup's first animation played, its light column hidden, its phantom placed, enabled);
// until then the respawn timer runs. Waiting: its phantom is checked. Collected: when its
// animation has finished it is disabled and, if attractable, put back at its initial matrix.
// A tracker not yet on a racing line is placed at the pod and set up as a navigation object (a
// pod, or one on a road (waypoint flag 8) or in a tunnel (flag 0x20); none when more than 30 off
// the surface); on a line the object is active only while the pod waits.
void WeaponPodInstanceNode::OnUpdate()
{
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (!(SeApp::ms_pSingleton->m_settings.m_toolMode == 0 || static_cast<int>(GameManager::ms_pSE_RTTI_SINGLETON->m_racingFlags) != 0) ||
		(m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return;
	}
	m_activateDelay -= frameTime;
	if (m_activateDelay > 0.0f)
	{
		return;
	}
	switch (m_state)
	{
	case WeaponPodState_Off:
		if (m_respawnTime == -1.0f || m_respawnDelay <= m_respawnTime)
		{
			m_respawnTime = 0.0f;
			if (m_pBehaviour != 0)
			{
				PlayAnimationByTag(m_pBehaviour->GetIdleAnimName(), 1);
			}
			SeInstanceTransformNode* const column = m_lightColumn.Get();
			if (column != 0)
			{
				column->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
			}
			UpdatePhantomPosition();
			Enable();
		}
		else
		{
			UpdateRespawnTimer(frameTime);
		}
		break;
	case WeaponPodState_Waiting:
		DoPhantomCheck();
		break;
	case WeaponPodState_Collected:
		if (IsRunningAnimations() == 0)
		{
			Disable();
			if (IsMagnetic() != 0)
			{
				m_bInheritTransforms = 1;
				SlSimdMath::CopyMatrix(m_local, m_initialMatrix);
				LocalMatrixChanged();
			}
		}
		UpdateRespawnTimer(frameTime);
		break;
	}
	NavRacingLineTracker* tracker = m_pTracker;
	if (tracker == 0)
	{
		return;
	}
	if (tracker->m_location.m_pLine == 0)
	{
		tracker->UpdatePosition(m_world.row[3], 0);
		tracker = m_pTracker;
		m_navObjectType = eNavObjectType_CarPod;
		if (tracker->m_location.m_pLine != 0)
		{
			if ((tracker->m_location.m_pLink->m_pFrom->m_lineFlags & kWaypointFlag_Plane) != 0)
			{
				m_navObjectType = eNavObjectType_PlanePod;
			}
			else if (((tracker->m_location.m_pLine != 0 ? tracker->m_location.m_pLink : 0)->m_pFrom->m_lineFlags & kWaypointFlag_Boat) != 0)
			{
				m_navObjectType = eNavObjectType_BoatPod;
			}
		}
		unsigned int infoFlags = NavObjectInfo::kKind_Static | NavObjectInfo::kClass_Low | NavObjectInfo::kFlag_Level4;
		if (m_navObjectType == eNavObjectType_BoatPod || m_navObjectType == eNavObjectType_CarPod)
		{
			const float distance = fabs(tracker->m_location.GetDistanceFromSurface());
			if (distance > 30.0)
			{
				m_navObjectType = eNavObjectType_None;
				infoFlags = NavObjectInfo::kKind_Static | NavObjectInfo::kFlag_Inactive;
			}
		}
		m_pTracker->m_navObjectInfo.Setup(static_cast<eNavObjectType>(m_navObjectType), 0.5f, 0.0f, 150.0f, infoFlags, -25.0f);
		if (m_navObjectType == eNavObjectType_PlanePod)
		{
			m_pTracker->m_navObjectInfo.m_flags = infoFlags | NavObjectInfo::kFlag_InstanceSurface;
		}
		else if (m_navObjectType != eNavObjectType_None)
		{
			m_pTracker->m_navObjectInfo.m_flags = infoFlags | NavObjectInfo::kFlag_InstancePlain;
		}
	}
	tracker = m_pTracker;
	if (tracker->m_location.m_pLine == 0 || m_navObjectType == eNavObjectType_None)
	{
		return;
	}
	if (m_state != WeaponPodState_Waiting)
	{
		tracker->m_navObjectInfo.m_flags |= NavObjectInfo::kFlag_Inactive;
		m_pTracker->m_navObjectInfo.m_type = eNavObjectType_None;
		return;
	}
	tracker->m_navObjectInfo.m_type = m_navObjectType;
	m_pTracker->m_navObjectInfo.m_flags &= ~NavObjectInfo::kFlag_Inactive;
}

SE_RTTI* WeaponPodDefinitionNode::GetSE_RTTI() const
{
	return &WeaponPodDefinitionNode::m_SE_RTTI;
}

SE_RTTI* WeaponPodDefinitionNode::GetSE_RTTIPtr() const
{
	return &WeaponPodDefinitionNode::m_SE_RTTI;
}

int WeaponPodDefinitionNode::OnReset()
{
	return 1;
}
