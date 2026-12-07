#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Race_GameTypeTilt.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCarriedObject.h"
#include "RacerCollisionSphere.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "WeaponObject.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "RacePosition.h"
#include "SlowdownSeverity.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeArenaBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "RacerNavMarker.h"
#include <math.h>
#include <stdio.h>
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "Libraries/Water/Common/Water13SplashDefinition.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "SlPhysics/Common/Shared/SlPhysicsBody.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/eRacerEvent.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// SlowdownSeverity is only forward declared in Types.h; it is passed as one 32-bit value.

namespace
{
	const int kBombModel = static_cast<int>(0xED7A765A);    // FNV "assets/default/gamemodes/scenes/arenabomb_entity.mb:se_entity_root_arenabomb.model"

	const unsigned int kRayMask = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Unknown200;

	// the race mode event
	enum eTiltEvent
	{
		kEvent_Spawn = 2,
		kEvent_Explode = 8,
		kEvent_NewHolder = 0x80
	};
}
// The host's update while running (run state 5): waiting (1) the spawn delay, then a random spawn
// point other than the last (event 2, state 3); chasing (2) a racer within 1.5 of the object
// scores 100 and takes it (event 0x80), the object retargets every half second, follows its
// route and speeds up (to 10) while it cannot see its goal, slowing (to 6) while it can; carried
// (5) until the fuse runs out: the explosion on the holder (event 8), the next spawn in 6 seconds,
// and a tidal wave from a holder on water heading along its heading.

void Race_GameTypeTilt::Reset()
{
	m_ghostHitTimer = 0.0f;
	m_holder = -1;
	m_spawnDelay = 3.0f;
	m_bombHolder = -1;
	m_state = TiltBombState_Delay;
	m_retargetTimer = 1.0f;
	m_interestedInVehicularCollision = 1;
	m_ghostCollisions = 1;
	m_chaseSpeed = 14.0f;
	m_ghostHittable = 1;
	m_explosionsLeft = 6;
	m_closestIndex = -1;
	Race_GameTypeBase::Reset();
}

void Race_GameTypeTilt::Completed()
{
	m_state = TiltBombState_Over;
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			RacerCarriedObject* const carried = static_cast<RacerCarriedObject*>(racer->m_services.GetService(ServiceHash_RACERCARRIEDOBJECT));
			if (carried != 0)
			{
				carried->Disable();
			}
		}
	}
}

void Race_GameTypeTilt::UpdateGameOverCheck()
{
	if (m_explosionsLeft <= 0)
	{
		SendNetMessage_RaceModeEvent(RaceHandler::m_pRacePositions[0].m_racer, ::eRaceModeEvent_GameWon, 0, 0);
	}
}

void Race_GameTypeTilt::UpdateCurrentPositions(RacePosition* positions)
{
	if (positions == 0)
	{
		return;
	}

	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		const RacerStats* const stats = RaceHandler::GetCar(i)->m_pRacerStats;
		const int score = stats->m_score;
		const int bonus = static_cast<int>(stats->m_laps);
		positions[i].m_racer = i;
		positions[i].m_key = static_cast<float>(score + bonus);
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

void Race_GameTypeTilt::ProcessVehicleTovehicleCollision(Racer* a, Racer* b)
{
	const int holder = m_bombHolder;
	if (holder == a->m_index || holder == b->m_index)
	{
		int score = 100;
		m_ghostHitTimer = 2.0f;
		if (m_fuse < 5.0f)
		{
			score = 500;
		}
		else if (m_fuse < 15.0f)
		{
			score = 300;
		}
		else if (m_fuse < 30.0f)
		{
			score = 200;
		}
		m_holder = holder;
		Racer* giver = b;
		Racer* receiver = a;
		if (holder == a->m_index)
		{
			giver = a;
			receiver = b;
		}
		if ((receiver->m_statusController.m_activeStatusMask & (::status_Ghost | ::status_Eliminated)) == 0 &&
			(receiver->m_statusController.m_activeStatusMask & ::status_Shield) == 0)
		{
			giver->SendNetMessage_Score(0, score);
			Race_GameTypeBase::SendNetMessage_RaceModeEvent(receiver->m_index, kEvent_NewHolder, 0, 0);
		}
	}
	else
	{
		m_ghostHitTimer = 0.1f;
	}
	if (static_cast<int>(m_ghostCollisions) != 0)
	{
		Race_GameTypeBase::ProcessGhostCollisions(a, b);
	}
}

void Race_GameTypeTilt::Explode(int racerIndex)
{
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer == 0)
	{
		return;
	}

	SlowdownSeverity severity;
	severity.m_value = SlowdownSeverity::kSeverity_Medium;
	WeaponObject::ApplyFullWeaponEffect(racer, ::status_SpinOut, severity);
	--m_explosionsLeft;

	RacerCarriedObject* const carried = static_cast<RacerCarriedObject*>(racer->m_services.GetService(ServiceHash_RACERCARRIEDOBJECT));
	if (carried != 0)
	{
		carried->Disable();
	}
	if (RaceHandler::m_ppCar != 0 && racerIndex < RaceHandler::m_iNumCarsInRace)
	{
		Racer* const car = RaceHandler::m_ppCar[racerIndex];
		if (car != 0)
		{
			RacerCollisionSphere* const sphere = static_cast<RacerCollisionSphere*>(car->m_services.GetService(ServiceHash_RACERCOLLISIONSPHERE));
			if (sphere != 0)
			{
				sphere->Disable();
			}
		}
	}
}

void Race_GameTypeTilt::SetBombHolder(unsigned int racerIndex)
{
	// take it off the previous holder
	const int previous = m_bombHolder;
	if (previous != -1)
	{
		const Racer* const previousRacer = RaceHandler::GetCar(previous);
		if (previousRacer != 0)
		{
			RacerCarriedObject* const carried = static_cast<RacerCarriedObject*>(previousRacer->m_services.GetService(ServiceHash_RACERCARRIEDOBJECT));
			if (carried != 0)
			{
				carried->Disable();
			}
			const Racer* const again = RaceHandler::GetCar(m_bombHolder);
			if (again != 0)
			{
				RacerCollisionSphere* const sphere = static_cast<RacerCollisionSphere*>(again->m_services.GetService(ServiceHash_RACERCOLLISIONSPHERE));
				if (sphere != 0)
				{
					sphere->Disable();
				}
			}
		}
	}

	m_bombHolder = racerIndex;
	m_state = TiltBombState_Carried;

	const Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer != 0)
	{
		RacerCarriedObject* const carried = static_cast<RacerCarriedObject*>(racer->m_services.GetService(ServiceHash_RACERCARRIEDOBJECT));
		if (carried != 0)
		{
			carried->Enable(kBombModel);
			carried->m_scale = 0.66f;
			carried->m_bob = 1;
		}
		RacerCollisionSphere* const sphere = static_cast<RacerCollisionSphere*>(racer->m_services.GetService(ServiceHash_RACERCOLLISIONSPHERE));
		if (sphere != 0)
		{
			sphere->Enable(3.0f);
		}
	}
}

void Race_GameTypeTilt::UpdateNavigationMarkers()
{
	const int count = RaceHandler::m_iNumActiveRacers;
	const TiltBombState state = m_state;
	if (state == TiltBombState_Carried)
	{
		for (int i = 0; i < count; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer == 0)
			{
				continue;
			}
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker == 0)
			{
				continue;
			}
			if (racer->IsUnderAiControl() || racer->m_control == ::EControlType_Remote)
			{
				marker->Disable(0xFFFFFFFF);
				continue;
			}
			const int holder = m_bombHolder;
			Racer* target = 0;
			if (i == holder)
			{
				SlSimdMath::SlVector4 here;
				here = racer->GetPhysPosition();
				float nearest = 9999.0f;
				for (int j = 0; j < count; ++j)
				{
					Racer* const other = RaceHandler::GetCar(j);
					if (j != i && other != 0 &&
						(other->m_statusController.m_activeStatusMask & (::status_Ghost | ::status_Eliminated)) == 0)
					{
						const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(other->GetPhysPosition()) - SlSimdMath::SlVec(here))).X();
						if (distance < nearest)
						{
							target = other;
							nearest = distance;
						}
					}
				}
			}
			else
			{
				target = RaceHandler::GetCar(holder);
			}
			if (target != 0)
			{
				marker->Enable(1, 0xFFFFFFFF, 1);
				const SlSimdMath::SlVector4 position = target->GetPhysPosition();
				marker->SetTargetPosn(position, 0);
			}
			else
			{
				marker->Disable(0xFFFFFFFF);
			}
		}
	}
	else if (state == TiltBombState_Waiting)
	{
		if (m_pObjectNode.Get() == 0)
		{
			return;
		}
		for (int i = 0; i < count; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer == 0 || racer->IsUnderAiControl() || racer->m_control == ::EControlType_Remote)
			{
				continue;
			}
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker != 0)
			{
				marker->Enable(1, 0xFFFFFFFF, 1);
				const SlSimdMath::SlVector4 position = m_pObjectNode->m_world.row[3];
				marker->SetTargetPosn(position, 0);
			}
		}
	}
	else
	{
		for (int i = 0; i < count; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer == 0)
			{
				continue;
			}
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker != 0)
			{
				marker->Disable(0xFFFFFFFF);
			}
		}
	}
}

void Race_GameTypeTilt::SetTargetToClosest()
{
	SlSimdMath::SlVector4 bomb;
	bomb = m_pObjectNode->m_world.row[3];
	float nearest = 9999.0f;
	Racer* closest = 0;
	int closestIndex = -1;
	const int count = RaceHandler::m_iNumActiveRacers;
	if (count <= 0)
	{
		return;
	}
	for (int i = 0; i < count; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if ((racer->m_statusController.m_activeStatusMask & ::status_Shield) == 0)
		{
			const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(racer->GetPhysPosition()) - SlSimdMath::SlVec(bomb))).X();
			if (distance < nearest)
			{
				closest = racer;
				closestIndex = i;
				nearest = distance;
			}
		}
	}
	if (closest == 0)
	{
		return;
	}
	m_navigation.SetTarget(closest, bomb, -1.0f);
	if (m_navigation.m_goalSeen != 0 && closestIndex != m_closestIndex)
	{
		m_closestIndex = closestIndex;
	}
}

void Race_GameTypeTilt::HostUpdate(float dt)
{
	if (m_ghostHitTimer > 0.0f)
	{
		m_ghostHitTimer = m_ghostHitTimer - dt;
	}
	if (m_runState != kGameTypeState_Running)
	{
		return;
	}
	if (m_state == TiltBombState_Delay)
	{
		m_spawnDelay = m_spawnDelay - dt;
		if (m_spawnDelay <= 0.0f)
		{
			int point = 0;
			m_retargetTimer = 1.0f;
			m_closestIndex = -1;
			if (m_spawnPointCount > 1)
			{
				do
				{
					do
					{
						unsigned int value = RandGame.genrand_u32();
						point = static_cast<char>(static_cast<char>(value) % static_cast<char>(m_spawnPointCount));
					} while (point == m_lastSpawn);
				} while (point >= m_spawnPointCount);
			}
			m_state = TiltBombState_SpawnSent;
			SendNetMessage_RaceModeEvent(0, kEvent_Spawn, point, 0);
		}
	}
	else if (m_state == TiltBombState_Waiting)
	{
		SlSimdMath::SlVector4 position;
		SlSimdMath::SlVec(m_pObjectNode->m_world.row[3]).Store(&position.X());
		const int numRacers = RaceHandler::m_iNumActiveRacers;
		for (int i = 0; i < numRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && m_pObjectNode.Get() != 0)
			{
				const SlSimdMath::SlVector4& at = racer->GetPhysPosition();
				const SlSimdMath::SlVec offset = SlSimdMath::SlVec(at) - SlSimdMath::SlVec(position);
				const float distance = SlSimdMath::Sqrt(SlSimdMath::Dot3(offset, offset)).X();
				if (distance < 1.5f)
				{
					racer->SendNetMessage_Score(0, 100);
					SendNetMessage_RaceModeEvent(i, kEvent_NewHolder, 1, 0);
					return;
				}
			}
		}
		m_retargetTimer = m_retargetTimer - dt;
		if (m_retargetTimer <= 0.0f)
		{
			SetTargetToClosest();
			m_retargetTimer = 0.5f;
		}
		m_navigation.Update(position, dt);
		if (m_navigation.m_goalSeen == 0)
		{
			m_closestIndex = -1;
			if (m_chaseSpeed < 10.0f)
			{
				m_chaseSpeed = dt / 5.0f + m_chaseSpeed;
			}
		}
		else
		{
			m_navigation.GetCurrentDest();
			if (m_chaseSpeed > 6.0f)
			{
				m_chaseSpeed = m_chaseSpeed - dt / 5.0f;
			}
		}
	}
	else if (m_state == TiltBombState_Carried)
	{
		m_closestIndex = -1;
		if (m_fuse <= 0.0f)
		{
			SendNetMessage_RaceModeEvent(m_bombHolder, kEvent_Explode, 0, 0);
			Racer* const holder = RaceHandler::GetCar(m_bombHolder);
			m_spawnDelay = 6.0f;
			m_retargetTimer = 1.0f;
			m_holder = -1;
			m_bombHolder = -1;
			m_state = TiltBombState_Delay;
			if (holder->m_driveMode == ::eDriveMode_Boat)
			{
				holder->GetPhysicsBody();
				float heading = 0.0f;
				float bank;
				float attitude;
				ExtractEulerAngles(holder->GetPhysicsBody()->m_shapeTransform, bank, heading, attitude);
				Water13TidalWave::Definition wave;
				wave.m_amplitude = 14.5f;
				wave.m_leadingWidth = 16.0f;
				wave.m_trailingWidth = 48.0f;
				wave.m_leadingPow = 3.0f;
				wave.m_trailingPow = 3.0f;
				wave.m_speed = 16.0f;
				wave.m_attackTime = 3.0f;
				wave.m_sustainTime = 1.0f;
				wave.m_decayTime = 6.0f;
				wave.m_direction = static_cast<float>(heading * static_cast<double>(kRadiansToDegrees));
				WaterManager::ms_pSE_RTTI_SINGLETON->Splash(holder->GetPhysPosition(), wave, 0x100000);
			}
		}
	}
}

// 0x0078FAD0 folded on PC with Race_GameTypeCheckpointChallenge::Init
void Race_GameTypeTilt::Init()
{
	Reset();
}

// 0x007A3F40 folded into Race_GameTypeBattle::GetInterestedInVehicularCollision on PC (identical code)
int Race_GameTypeTilt::GetInterestedInVehicularCollision()
{
	return m_interestedInVehicularCollision != 0 && m_ghostHitTimer <= 0.0f;
}

void Race_GameTypeTilt::RaceEventInterface(int racerIndex, int event, int, void*)
{
	switch (event)
	{
	case ::eRacerEvent_Ghost:
	case ::eRacerEvent_GhostHittable:
	case ::eRacerEvent_Eliminated:
	{
		const Racer* const racer = RaceHandler::GetCar(racerIndex);
		if (racer != 0)
		{
			RacerCollisionSphere* const sphere = static_cast<RacerCollisionSphere*>(racer->m_services.GetService(ServiceHash_RACERCOLLISIONSPHERE));
			if (sphere != 0)
			{
				sphere->Disable();
			}
		}
		break;
	}
	}
}

// The ray that finds the ground below the bomb joins the collision world (the destructor takes it out).
Race_GameTypeTilt::Race_GameTypeTilt()
{
	Reset();
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
}

Race_GameTypeTilt::~Race_GameTypeTilt()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
}

void Race_GameTypeTilt::ModeUpdate(float deltaTime)
{
	if (m_state == TiltBombState_Carried)
	{
		if (m_fuse > 0.0f)
		{
			m_fuse -= deltaTime;
		}
		// the last ten seconds: the carried bomb starts to flash
		if (m_fuse < 10.0f)
		{
			const Racer* const holder = RaceHandler::GetCar(m_bombHolder);
			if (holder != 0)
			{
				RacerCarriedObject* const carried = static_cast<RacerCarriedObject*>(holder->m_services.GetService(ServiceHash_RACERCARRIEDOBJECT));
				if (carried != 0)
				{
					carried->m_pulse = 1;
				}
			}
		}
	}

	if (!Network_IsNetworkGame() || Network_AmIHost())
	{
		HostUpdate(deltaTime);
	}

	// everybody still in the game collects survival time
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0 &&
				(racer->m_statusController.m_activeStatusMask & (::status_Ghost | ::status_Eliminated)) == 0)
			{
				stats->m_surviveTime += deltaTime;
			}
		}
	}
	UpdateNavigationMarkers();
}

void Race_GameTypeTilt::OnNetMessage_RaceModePosn(int, SlSimdMath::SlVector4& offset)
{
	using namespace SlSimdMath;
	const SeInstanceTransformNode* const node = m_pObjectNode.Get();
	if (node == 0)
	{
		return;
	}
	const SlVector4 row0 = node->m_world.row[0];
	const SlVector4 row1 = node->m_world.row[1];
	const SlVector4 row2 = node->m_world.row[2];
	SlVector4 position = SlVec(offset) + node->m_world.row[3];
	const SlVector4 start = SlVec(cYAxis) + SlVec(position);
	const SlVector4 down = SlVec(_mm_setr_ps(0.0f, -2.0f, 0.0f, 0.0f));
	if (m_ray.RayCast(start, down, kRayMask, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		const SlVector4 hit = m_ray.m_pResults->m_point;
		position.Y() = hit.Y() + 1.0f;
	}
	{
		SeInstanceTransformNode* node = m_pObjectNode.Get();
		SlVec(row0).Store(node->m_world.row[0]);
		SlVec(row1).Store(node->m_world.row[1]);
		SlVec(row2).Store(node->m_world.row[2]);
		SlVec(position).Store(node->m_world.row[3]);
		node->SignalDirty();
		node = m_pObjectNode.Get();
		SlVec(row0).Store(node->m_local.row[0]);
		SlVec(row1).Store(node->m_local.row[1]);
		SlVec(row2).Store(node->m_local.row[2]);
		SlVec(position).Store(node->m_local.row[3]);
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
	}
}

// EnableGameNodes: on enable the bomb spawn points "ChaoLoc1".."ChaoLoc8" are found by tag through the manager
// (kept as SePtrs in an 8 byte slot array, with a count). The found array is reused for every tag and its first
// node is taken each time. Always 1.
int Race_GameTypeTilt::EnableGameNodes(unsigned int enable)
{
	if (enable == 0)
	{
		return 1;
	}
	Se_TPointerArray<SeManagedNode > found;
	m_spawnPointCount = 0;
	SeManagerBase* const manager = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
	if (manager != 0)
	{
		for (unsigned int i = 0; i < 8; ++i)
		{
			char tag[0x104];
			sprintf_s(tag, 0x100, "ChaoLoc%i", i + 1);
			if (manager->FindInstancesByTag(tag, found) == 0)
			{
				continue;
			}
			const SePtr<SeInstanceTransformNode > node(static_cast<SeInstanceTransformNode*>(found[0]));
			const int slot = m_spawnPointCount;
			m_spawnPointCount = slot + 1;
			m_spawnNodes[slot] = node;
		}
	}
	return 1;
}

// the tilt object (an SePtr) taken out of the graph and dropped.
void Race_GameTypeTilt::RemoveObject()
{
	if (m_pObjectNode.Get() != 0)
	{
		m_pObjectNode->RemoveFromGraph(1);
	}
	m_pObjectNode = static_cast<SeInstanceTransformNode*>(0);
}

void Race_GameTypeTilt::CreateObject()
{
	if (m_pObjectNode.Get() != 0)
	{
		m_pObjectNode->RemoveFromGraph(1);
	}
	m_pObjectNode = static_cast<SeInstanceTransformNode*>(0);
	SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(0xED7A765Au).Get();    // FNV "assets/default/gamemodes/scenes/arenabomb_entity.mb:se_entity_root_arenabomb.model"
	if (definition == 0)
	{
		return;
	}
	SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
	if (root == 0)
	{
		return;
	}
	const SePtr<SeInstanceTransformNode > object(static_cast<SeInstanceTransformNode*>(definition->Instance(0, root, 1).Get()));
	m_pObjectNode = SePtr<SeInstanceTransformNode >(object.Get());
	m_pObjectNode->m_bInheritTransforms = 0;
}

void Race_GameTypeTilt::Spawn(int point)
{
	using namespace SlSimdMath;
	CreateObject();
	if (m_spawnNodes[point].Get() == 0 || m_pObjectNode.Get() == 0)
	{
		return;
	}
	m_lastSpawn = point;
	SlVector4 position = m_spawnNodes[point]->m_world.row[3];
	const SlVector4 down = SlVec(_mm_setr_ps(0.0f, -2.5f, 0.0f, 0.0f));
	if (m_ray.RayCast(position, down, kRayMask, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		const SlVector4 hit = m_ray.m_pResults->m_point;
		position.Y() = hit.Y() + 1.0f;
	}
	SetTargetToClosest();
	m_navigation.SetUseLOSTest(1);
	SeInstanceTransformNode* node = m_pObjectNode.Get();
	SlVec(cXAxis).Store(node->m_world.row[0]);
	SlVec(cYAxis).Store(node->m_world.row[1]);
	SlVec(cZAxis).Store(node->m_world.row[2]);
	SlVec(position).Store(node->m_world.row[3]);
	node->SignalDirty();
	node = m_pObjectNode.Get();
	SlVec(cXAxis).Store(node->m_local.row[0]);
	SlVec(cYAxis).Store(node->m_local.row[1]);
	SlVec(cZAxis).Store(node->m_local.row[2]);
	SlVec(position).Store(node->m_local.row[3]);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
	}
	m_state = TiltBombState_Waiting;
}

void Race_GameTypeTilt::OnNetMessage_RaceModeEvent(int racerIndex, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		Completed();
		break;
	case kEvent_Spawn:
		m_state = TiltBombState_Spawning;
		m_spawnPoint = value;
		Spawn(value);
		return;
	case kEvent_Explode:
		Explode(racerIndex);
		return;
	case kEvent_NewHolder:
		if (value != 0)
		{
			// picked up from the ground: start the fuse
			m_fuse = 10.0f;
			RemoveObject();
		}
		SetBombHolder(static_cast<unsigned int>(racerIndex));
		break;
	default:
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racerIndex, event, value, extra);
}
