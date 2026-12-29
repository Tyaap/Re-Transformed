#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Race_GameTypeItemCollect.h"
#include "Racer.h"
#include "CarRaceStats.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "TargetSmash_Target.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "SeRender/Common/SeEntityManager.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "Race_GameTypeTargetSmash.h"
#include "ResourceList.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "GameConfig.h"
#include "GameDatabase.h"
#include "NetworkFEHelpers.h"
#include "GenHashTable_GameHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "StatusEffect.h"
#include "VehicleAudioTweaks.h"
#include <string.h>

class SlXMLAttribute;

// The item collection mode: a fixed array of targets (0x90 bytes each, count) to be collected, a setup
// block (time limit, total needed, "ghost racers") and "over". The mode ends when the players together
// have collected enough or the clock runs out. Mode events: 1 over, 4 target hit.

namespace
{
	// Guessed: the name.
	enum
	{
		kModeEvent_TargetHit = 4
	};
	const int kRaceEvent_TargetHit = static_cast<int>(HASH_TargetSmash);
}

TargetSmashDifficulty Race_GameTypeItemCollect::m_Setup[4] = {
	{ 60.0f, 100, 0 },
	{ 60.0f, 100, 0 },
	{ 60.0f, 100, 0 },
	{ 60.0f, 100, 0 }
};  // 0x00B8B2E8

// the target smash settings of each difficulty (0x0C bytes each: the target score,
// the time allowed 1 .. 10000 s and the ghost mode) under the tuning sheet's group ("ItemCollect" without
// one), hardest first.
void Race_GameTypeItemCollect::SerialiseModeXmlData(SlXMLAttribute* xml, unsigned int flags)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "ItemCollect";
	}
	if (flags == 0)
	{
		return;
	}
	const char* const names[4] = { "Easy", "Normal", "Hard", "VeryHard" };
	SlXMLAttribute* const group = SlXML::AccessAttribute(xml, sheet, flags, 1);
	for (int i = 3; i >= 0; --i)
	{
		SlXMLAttribute* const difficulty = SlXML::AccessAttribute(group, names[i], flags, 1);
		if (difficulty != 0)
		{
			TargetSmashDifficulty& setup = m_Setup[i];
			SlXML::AccessS32(difficulty, "TargetSmashTargetScore", &setup.m_targetScore, flags, 1, 1000);
			SlXML::AccessF32(difficulty, "TargetSmashTimeAllowed", &setup.m_timeAllowed, flags, 0.0f, 10000.0f, 1.0f);
			SlXML::AccessBool(difficulty, "GhostMode", &setup.m_ghostMode, flags);
		}
	}
}

void Race_GameTypeItemCollect::UpdateTargets()
{
	TargetSmash_Target* target = m_targets;
	for (unsigned int i = 0; i < m_numTargets; ++i, ++target)
	{
		if (static_cast<int>(target->m_active) != 0)
		{
			target->CheckHitByWeapon();
		}
		target->MoveTarget();
	}
}

void Race_GameTypeItemCollect::UpdateGameOverCheck()
{
	// everything collected between all the players?
	int total = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			const Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0 && racer->m_pRacerStats != 0)
			{
				total += racer->m_pRacerStats->m_score;
			}
		}
	}
	if (total >= m_pSetup->m_targetScore)
	{
		SendNetMessage_RaceModeEvent(0, eRaceModeEvent_GameWon, 0, 0);
	}
}

// A racer out of the mode (net event 0x800, shared with target smash): the eliminated status
// (0x4000000) for practically ever (3.4e37 s) and its camera to mode 4.
void Race_GameTypeItemCollect::Eliminated(int racerIndex)
{
	Racer* racer = 0;
	if (RaceHandler::m_ppCar != 0 && racerIndex >= 0 && racerIndex < RaceHandler::m_iNumCarsInRace)
	{
		racer = RaceHandler::m_ppCar[racerIndex];
	}
	if (racer == 0)  // not in the original: the test
	{
		return;
	}
	racer->m_statusController.SetStatus(status_Eliminated, kStatusForever);
	racer->m_pGameCamera->SwitchTo(GameCamera::kCamera_TrackSide);
}

void Race_GameTypeItemCollect::SetGhostMode(unsigned int ghost)
{
	static unsigned int lastGhost = 0;  // 0x00C4B694 the mode last set
	const unsigned int numRacers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	if (ghost == lastGhost)
	{
		return;
	}
	lastGhost = ghost;

	// the racers pass through each other: switch the vehicle to vehicle filter bits of all bodies
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && static_cast<int>(i) >= 0 && static_cast<int>(i) < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0)
			{
				{
					unsigned int filter = racer->m_models[eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
					if (ghost == 0)
					{
						filter |= CollisionTypes_Racer | CollisionTypes_Weapon;
					}
					else
					{
						filter &= ~(CollisionTypes_Racer | CollisionTypes_Weapon);
					}
					racer->m_models[eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = filter;
				}
				{
					unsigned int filter = racer->m_models[eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
					if (ghost == 0)
					{
						filter |= CollisionTypes_Racer | CollisionTypes_Weapon;
					}
					else
					{
						filter &= ~(CollisionTypes_Racer | CollisionTypes_Weapon);
					}
					racer->m_models[eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = filter;
				}
				{
					unsigned int filter = racer->m_models[eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
					if (ghost == 0)
					{
						filter |= CollisionTypes_Racer | CollisionTypes_Weapon;
					}
					else
					{
						filter &= ~(CollisionTypes_Racer | CollisionTypes_Weapon);
					}
					racer->m_models[eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = filter;
				}
			}
		}
	}
}

void Race_GameTypeItemCollect::RaceEventInterface(int racerIndex, int event, int param, void*)
{
	if (RaceHandler::m_ppCar != 0 && racerIndex >= 0 && racerIndex < RaceHandler::m_iNumCarsInRace &&
		RaceHandler::m_ppCar[racerIndex] != 0 && event == kRaceEvent_TargetHit && static_cast<char>(m_runState) == kGameTypeState_Running &&
		m_over == 0)
	{
		SendNetMessage_RaceModeEvent(racerIndex, kModeEvent_TargetHit, param, 0);
	}
}

void Race_GameTypeItemCollect::ModeUpdate(float)
{
	SetGhostMode(m_pSetup->m_ghostMode);
	UpdateTargets();
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
	// out of time
	if (static_cast<char>(m_runState) == kGameTypeState_Running && m_over == 0 && m_time <= 0.0f)
	{
		SendNetMessage_RaceModeEvent(0, eRaceModeEvent_GameWon, 0, 0);
	}
}

// releases the scene nodes: each of the 200 targets is destroyed in turn, then the phantom.
void Race_GameTypeItemCollect::ReleaseSceneNodes()
{
	for (int i = 0; i < 200; ++i)
	{
		m_targets[i].Destroy();
	}
	m_phantom.Release();
}

Race_GameTypeItemCollect::~Race_GameTypeItemCollect()
{
	ReleaseSceneNodes();
}

void Race_GameTypeItemCollect::Reset()
{
	for (unsigned int i = 0; i < m_numTargets; ++i)
	{
		TargetSmash_Target& target = m_targets[i];
		target.Reset();
		target.m_pObjectNode->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
		target.m_pCollisionNode->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	m_gameNodesEnabled = 0;
	m_over = 0;
	m_endMarker = 1234;
	InitialiseTimer(m_pSetup->m_timeAllowed, 0.0f, 1, 1, 30.0f);
}

void Race_GameTypeItemCollect::Init()
{
	m_pSetup = m_Setup;
	m_phantom = SeCreateNode<TriggerPhantomDefinitionNode>();
	m_phantom->m_widthRadius = 2.0f;
	m_phantom->m_height = 2.0f;
	m_phantom->m_depth = 1.0f;
	m_phantom->m_shape = eTriggerPhantomShape_Box;
	for (unsigned int i = 0; i < 200; ++i)
	{
		m_targets[i].Init();
	}
	m_collectedCount = 0;
	m_numTargets = 0;
	Reset();
}

// A racer smashed the target: its muzzle flash where the target is, the target and its collision go out of
// the scene and the racer scores one.
void Race_GameTypeItemCollect::TargetSmash(int racerIndex, int targetIndex)
{
	if (static_cast<unsigned int>(targetIndex) >= m_numTargets || RaceHandler::GetCar(racerIndex) == 0)  // not in the original: the test
	{
		return;
	}
	const SePtr<SeInstanceTransformNode> node = m_targets[targetIndex].m_pObjectNode;
	if (node != 0)
	{
		InstanceParticles("SeDefinitionParticleSystem_Straight_MuzzleFlash_01", m_targets[targetIndex].m_matrix, 0);
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		m_targets[targetIndex].m_pCollisionNode->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		RaceHandler::GetCar(racerIndex)->m_pRacerStats->m_score = RaceHandler::GetCar(racerIndex)->m_pRacerStats->m_score + 1;
	}
}

// A race mode event from the network: 1 ends the mode, 4 is a target smashed by the
// racer, 0x800 the racer eliminated; the base class handles every event too.
void Race_GameTypeItemCollect::OnNetMessage_RaceModeEvent(int racer, int event, int data, int extra)
{
	switch (event)
	{
	case eRaceModeEvent_GameWon:
		m_over = 1;
		break;
	case kModeEvent_TargetHit:
		TargetSmash(racer, data);
		break;
	case eRaceModeEvent_Finished:
		Eliminated(racer);
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, data, extra);
}

// the node is flagged (1) and its children walked: folders are searched in turn, and every locator
// (while there is room for another target) gets a banana instanced under the track at its place, with the phantom's
// collision. Locators named "...Move..." give a moving banana (speed 0.1).
int Race_GameTypeItemCollect::SpawnTargets(SePtr<SeGraphNode> node)
{
	if (node.Get() == 0)
	{
		return 0;
	}
	node.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	SePtr<SeGraphNode> child = node->m_pFirstChild;
	while (child.Get() != 0)
	{
		if (child->IsA(SeInstanceFolderNode::m_SE_RTTI))
		{
			SpawnTargets(child);
		}
		else if (child->IsA(SeInstanceLocatorNode::m_SE_RTTI) && m_numTargets < 200)
		{
			float speed = 0.0f;
			if (strstr(child->GetTag(), "Move") != 0)
			{
				speed = 0.1f;
			}
			SeInstanceNode* const track = RaceHandler::m_pTrack->m_pRoot.Get();
			SeDefinitionNode* const banana = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(
				"assets/default/gamemodes/scenes/fruitbanana_entity.mb:se_entity_root_fruitbanana.model").Get();
			m_targets[m_numTargets].m_pObjectNode = SePtr<SeInstanceTransformNode>(banana->Instance(0, track, 0));
			if (m_targets[m_numTargets].m_pObjectNode.Get() != 0)
			{
				SeInstanceTransformNode* const locator = static_cast<SeInstanceTransformNode*>(child.Get());
				m_targets[m_numTargets].AddCollisionNode(m_numTargets, m_phantom.Get());
				locator->SignalDirty();
				locator->m_bLocalChanged = 1;
				SlSimdMath::SlMat(locator->m_local).Store(m_targets[m_numTargets].m_matrix);
				SeInstanceTransformNode* const object = m_targets[m_numTargets].m_pObjectNode.Get();
				object->SignalDirty();
				object->m_bLocalChanged = 1;
				locator->SignalDirty();
				locator->m_bLocalChanged = 1;
				SlSimdMath::SlMat(locator->m_local).Store(object->m_local);
				m_targets[m_numTargets].m_spawned = 1;
				m_targets[m_numTargets].m_moveFlags = 0;
				m_targets[m_numTargets].m_moveSpeed = speed;
				m_targets[m_numTargets].m_popupMax = 1.0f;
				m_targets[m_numTargets].m_startPosition = object->m_local.row[3];
				++m_numTargets;
			}
		}
		child = SePtr<SeGraphNode>(child->m_pNextSibling);
	}
	return 0;
}

Race_GameTypeItemCollect::Race_GameTypeItemCollect()
{
	m_endMarker = 0x12345678;
}

// after the base game nodes, enabling marks the mode on, and the first time the targets
// are spawned from the "ItemCollect_InstanceData" folder.
int Race_GameTypeItemCollect::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_gameNodesEnabled = 1;
	}
	if (m_numTargets == 0)
	{
		const SePtr<SeGraphNode> folder(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance("ItemCollect_InstanceData"));
		if (folder.Get() != 0)
		{
			SpawnTargets(folder);
		}
	}
	return 1;
}

// 0x007A2F70
void Race_GameTypeItemCollect::UpdateCurrentPositions(RacePosition* positions)
{
	const int active = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	for (int i = 0; i < active; ++i)
	{
		const Racer* const racer = RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace ? 0 : RaceHandler::m_ppCar[i];
		positions[i].m_racer = i;
		positions[i].m_key = racer != 0 ? static_cast<float>(racer->m_pRacerStats->m_score) : 0.0f;  // not in the original: the null test
	}
	m_sortAscending = 0;
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}
