#include "WTEventInfo.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Race_GameTypeItemCollect.h"
#include "Race_GameTypeTargetSmash.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "ResourceList.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "TargetSmash_Target.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"

#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "GameConfig.h"
#include "GameDatabase.h"
#include <new>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The "target smash" (shooting range) mode: targets (0x90 bytes each, array, count) are placed along
// the track; hitting one scores its value. A smashed target (its "active" word is zero) comes back
// after a regeneration time (its timer). Mode events: 2 regenerate a target, 4 target smashed,
// 0x800 racer finished.
// The tuning's names follow the worksheet columns or are
// descriptive.

TargetSmashSetup Race_GameTypeTargetSmash::m_Setup = { 180.0f, 60.0f, 200,{ 15, 10, -2, 3 },{ 1, 1, 2, 4, 15, 2, 6, 1, 0 }, 0, 10.0f };  // 0x00B89420

namespace
{
	// Guessed: the names.
	enum
	{
		kModeEvent_Regenerate = 2,
		kModeEvent_Smashed = 4
	};

	const int kRaceEvent_TargetHit = static_cast<int>(HASH_TargetSmash);

	const float kWarningTime = 30.0f;

	// the target types, after the locator tags (Target_1 .. 5, TargetAir_, TargetWater_, Target_Collect, ...); Count:
	// the types with a score (the setup's values from m_targetValues on)
	enum
	{
		kType_Target1 = 0,
		kType_Target2 = 1,
		kType_Target3 = 2,
		kType_Target4 = 3,
		kType_Target5 = 4,
		kType_Air1 = 5,
		kType_Air2 = 6,
		kType_Air3 = 7,
		kType_Water1 = 8,
		kType_Water2 = 9,
		kType_Water3 = 10,
		kType_Collect = 11,
		kType_Checkpoint = 12,
		kType_Count = 13,
		kType_Finish = 999
	};
}

// Resetting the targets and the round timer (the time limit counting down, a 30 s warning),
// switching the game nodes on, the mode events (1 completed, 2 regenerate, 4 smashed, 0x100 / 0x800
// a racer out: Eliminated is the body shared with the item collect mode) and loading
// the tuning file. The game nodes are on, completed, reset pending.
static const char* SetupSpreadsheetTS = "GameData\\TargetSmash_Tuning.dat";    // 0x00B89468

// SetupLoadInit reads the tuning sheet the front end asks for (else the world tour event's sheet,
// else "TargetSmash_1_Tuning") for the selected difficulty and resets the mode.

void Race_GameTypeTargetSmash::PopulateSetup(ExcelData* data, const char* sheetName, unsigned int columnIndex)
{
	if (data == 0)
	{
		return;
	}
	Worksheet* const sheet = data->GetWorksheet(sheetName);
	if (sheet == 0)
	{
		return;
	}
	Column* const column = sheet->GetColumnByIndex(columnIndex);
	if (column == 0)
	{
		return;
	}

	m_Setup.m_timeLimit = static_cast<float>(column->GetInt("Time_Limit", 0));
	m_Setup.m_targetScore = column->GetInt("Target_Score", 0);
	m_Setup.m_targetValues[0] = column->GetInt("Target_1_Value", 0);
	m_Setup.m_targetValues[1] = column->GetInt("Target_2_Value", 0);
	m_Setup.m_targetValues[2] = column->GetInt("Target_3_Value", 0);
	m_Setup.m_targetValues[3] = column->GetInt("Target_4_Value", 0);
}

void Race_GameTypeTargetSmash::Reset()
{
	for (unsigned int i = 0; i < m_numTargets; ++i)
	{
		m_pTargets[i].Reset();
	}
	m_nodesOn = 0;
	m_completed = 0;
	m_resetPending = 1;
	InitialiseTimer(m_Setup.m_timeLimit, 0.0f, 1, 1, kWarningTime);
}

int Race_GameTypeTargetSmash::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_nodesOn = 1;
	}
	return 1;
}

void Race_GameTypeTargetSmash::TargetRegenerate(int targetIndex)
{
	(m_pTargets + static_cast<unsigned int>(targetIndex))->Activate(1);
	(m_pTargets + static_cast<unsigned int>(targetIndex))->SetPopup(0);
}

void Race_GameTypeTargetSmash::UpdateTargets()
{
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	for (unsigned int i = 0; i < m_numTargets; ++i)
	{
		TargetSmash_Target* const target = m_pTargets + i;
		if (static_cast<int>(target->m_active) == 0)
		{
			// smashed: bring it back after the regeneration time (the host decides)
			if (m_Setup.m_regenerateTime > 0.0f)
			{
				(m_pTargets + i)->m_regenTimer += frameTime;
				if ((m_pTargets + i)->m_regenTimer >= m_Setup.m_regenerateTime &&
					(!Network_IsNetworkGame() || Network_AmIHost()))
				{
					SendNetMessage_RaceModeEvent(0, kModeEvent_Regenerate, static_cast<int>(i), 0);
				}
			}
		}
		else
		{
			target->CheckHitByWeapon();
			(m_pTargets + i)->MoveTarget();
			(m_pTargets + i)->SetPopup(1);
		}
	}
}

void Race_GameTypeTargetSmash::SetGhostMode(unsigned int ghost)
{
	static unsigned int oldboo = 0;  // 0x00C4A594 the mode last set
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	if (ghost == oldboo)
	{
		return;
	}
	oldboo = ghost;

	// the racers pass through each other: switch the vehicle to vehicle filter bits of all bodies
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && static_cast<int>(i) >= 0 && static_cast<int>(i) < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0)
			{
				unsigned int filter = racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
				if (ghost == 0)
				{
					filter |= 0x90;
				}
				else
				{
					filter &= 0xFFFFFF6F;
				}
				racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = filter;
				filter = racer->m_models[::eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
				if (ghost == 0)
				{
					filter |= 0x90;
				}
				else
				{
					filter &= 0xFFFFFF6F;
				}
				racer->m_models[::eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = filter;
				filter = racer->m_models[::eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
				if (ghost == 0)
				{
					filter |= 0x90;
				}
				else
				{
					filter &= 0xFFFFFF6F;
				}
				racer->m_models[::eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = filter;
			}
		}
	}
}

void Race_GameTypeTargetSmash::RaceEventInterface(int racerIndex, int event, int param, void*)
{
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace ||
		RaceHandler::m_ppCar[racerIndex] == 0)
	{
		return;
	}
	if (event == kRaceEvent_TargetHit)
	{
		SendNetMessage_RaceModeEvent(racerIndex, kModeEvent_Smashed, param, 0);
	}
	else if (event == HASH_FinishLine)
	{
		SendNetMessage_RaceModeEvent(racerIndex, ::eRaceModeEvent_Finished, param, 0);
	}
}

// TargetSmash: a racer hit a live target. It explodes (a muzzle flash for the types 11 and 12,
// a crate explosion otherwise) and goes down; the finish target (type 999) tells everyone the
// racer finished, any other scores its type's value (the value table, types
// 0 .. 12) to the racer's stats unless the mode only counts hits.
void Race_GameTypeTargetSmash::TargetSmash(int racer, int target)
{
	TargetSmash_Target* const record = &m_pTargets[target];
	if (static_cast<int>(record->m_active) == 0)
	{
		return;
	}
	const unsigned int type = record->m_type;
	if (type == kType_Collect || type == kType_Checkpoint)
	{
		InstanceParticles("SeDefinitionParticleSystem_Straight_MuzzleFlash_01", record->m_matrix, 0);
	}
	else
	{
		InstanceParticles("SeDefinitionParticleSystem_Crate_A_EXP", record->m_matrix, 0);
	}
	m_pTargets[target].Activate(0);
	if (type == kType_Finish)
	{
		Race_GameTypeBase::SendNetMessage_RaceModeEvent(racer, ::eRaceModeEvent_Finished, 0, 0);
		return;
	}
	const int* const values = m_Setup.m_targetValues;
	const int value = type < kType_Count ? values[type] : 0;
	m_pTargets[target].m_regenTimer = 0.0f;
	if (m_completed == 0 && value != 0 && RaceHandler::m_ppCar != 0 && racer >= 0 && racer < RaceHandler::m_iNumCarsInRace)
	{
		Racer* const car = RaceHandler::m_ppCar[racer];
		if (car != 0)
		{
			car->m_pRacerStats->m_score += value;
		}
	}
}

void Race_GameTypeTargetSmash::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		m_completed = 1;
		break;
	case kModeEvent_Regenerate:
		TargetRegenerate(value);
		break;
	case kModeEvent_Smashed:
		TargetSmash(racer, value);
		break;
	case ::eRaceModeEvent_Eliminated:
	case ::eRaceModeEvent_Finished:
		Eliminated(racer);
		break;
	default:
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

void Race_GameTypeTargetSmash::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheetTS));
}

void Race_GameTypeTargetSmash::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheetTS));
	if (data == 0)
	{
		return;
	}
	excel.InitHashes();
	excel.m_base = static_cast<ExcelDataHeader*>(data);
	excel.FixupData();
	const int difficulty = g_GameConfig.m_difficulty;
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "TargetSmash_1_Tuning";
		const int event = GetWTEventId();
		if (event != -1)
		{
			sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
		}
	}
	PopulateSetup(&excel, sheet, difficulty);
	Reset();
}

// The target smash mode: the arena base, then its six trigger phantom definitions (empty).

Race_GameTypeTargetSmash::Race_GameTypeTargetSmash()
{
}

// Init: six trigger phantom definitions (SePtrs) of the target sizes (width and
// height pairs: 1.5 x 2, 2 x 2, 2.5 x 2, 3 x 2, 3 x 2 and 20 x 20; depth 1, one shape), the
// counters cleared and the mode reset.

void Race_GameTypeTargetSmash::Init()
{
	float sizes[12];
	sizes[0] = 1.5f;
	sizes[1] = 2.0f;
	sizes[2] = 2.0f;
	sizes[3] = 2.0f;
	sizes[4] = 2.5f;
	sizes[5] = 2.0f;
	sizes[6] = 3.0f;
	sizes[8] = 3.0f;
	sizes[7] = 2.0f;
	sizes[9] = 2.0f;
	sizes[10] = 20.0f;
	sizes[11] = 20.0f;
	for (int i = 0; i < 6; ++i)
	{
		m_phantomDefinitions[i] = SeCreateNode<TriggerPhantomDefinitionNode>();
		m_phantomDefinitions[i]->m_widthRadius = sizes[i * 2];
		m_phantomDefinitions[i]->m_height = sizes[i * 2 + 1];
		m_phantomDefinitions[i]->m_depth = 1.0f;
		m_phantomDefinitions[i]->m_shape = ::eTriggerPhantomShape_Box;
	}
	m_targetsSetUp = 0;
	m_numTargets = 0;
	Reset();
}

void Race_GameTypeTargetSmash::ResetActual()
{
	const SePtr<SeInstanceNode> folder(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance("TargetSmash_InstanceData").Get());
	SeInstanceNode* const node = folder.Get();
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	m_resetPending = 0;
}

// The targets of a track folder: each child that is a folder is counted in turn, each locator is
// one more target.

void Race_GameTypeTargetSmash::CountTargets(SePtr<SeInstanceNode> folder)
{
	SeInstanceNode* const node = folder.Get();
	if (node == 0)
	{
		return;
	}
	for (SePtr<SeGraphNode> child(node->m_pFirstChild); child.Get() != 0; child = SePtr<SeGraphNode>(child->m_pNextSibling.Get()))
	{
		SeGraphNode* const object = child.Get();
		if (object->IsA(SeInstanceFolderNode::m_SE_RTTI) != 0)
		{
			CountTargets(SePtr<SeInstanceNode>(static_cast<SeInstanceNode*>(object)));
		}
		else if (object->IsA(SeInstanceLocatorNode::m_SE_RTTI) != 0)
		{
			++m_numTargets;
		}
	}
}

// The targets of a track folder (shown) for a lap: each child folder is set up in turn; each
// locator whose first child is an entity is a target, its type named by the locator's tag
// ("Move" in it makes the target move), its collision phantom picked by the type, its matrix and
// start position taken from the entity. Pop-up heights: air targets 8, water targets 4, others 1.

int Race_GameTypeTargetSmash::SetupTrackTargetsByLap(SePtr<SeInstanceNode> folder, unsigned int lap)
{
	SeInstanceNode* const node = folder.Get();
	if (node == 0)
	{
		return 0;
	}
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	for (SePtr<SeGraphNode> child(node->m_pFirstChild); child.Get() != 0; child = SePtr<SeGraphNode>(child->m_pNextSibling.Get()))
	{
		SeGraphNode* const object = child.Get();
		if (object->IsA(SeInstanceFolderNode::m_SE_RTTI) != 0)
		{
			SetupTrackTargetsByLap(SePtr<SeInstanceNode>(static_cast<SeInstanceNode*>(object)), lap);
			continue;
		}
		if (object->IsA(SeInstanceLocatorNode::m_SE_RTTI) == 0)
		{
			continue;
		}
		TargetSmash_Target& target = m_pTargets[m_numTargets];
		{
			const SePtr<SeGraphNode> first(object->m_pFirstChild);
			if (first.Get() != 0 && first->IsA(SeInstanceEntityNode::m_SE_RTTI) != 0)
			{
				target.m_pObjectNode = first;
			}
		}
		unsigned int type = kType_Target1;
		if (strstr(object->GetTag(), "Target_2") != 0)
		{
			type = kType_Target2;
		}
		else if (strstr(object->GetTag(), "Target_3") != 0)
		{
			type = kType_Target3;
		}
		else if (strstr(object->GetTag(), "Target_4") != 0)
		{
			type = kType_Target4;
		}
		else if (strstr(object->GetTag(), "Target_5") != 0)
		{
			type = kType_Target5;
		}
		else if (strstr(object->GetTag(), "Target_Finish") != 0)
		{
			type = kType_Finish;
		}
		else if (strstr(object->GetTag(), "TargetAir_1") != 0)
		{
			type = kType_Air1;
		}
		else if (strstr(object->GetTag(), "TargetAir_2") != 0)
		{
			type = kType_Air2;
		}
		else if (strstr(object->GetTag(), "TargetAir_3") != 0)
		{
			type = kType_Air3;
		}
		else if (strstr(object->GetTag(), "TargetWater_1") != 0)
		{
			type = kType_Water1;
		}
		else if (strstr(object->GetTag(), "TargetWater_2") != 0)
		{
			type = kType_Water2;
		}
		else if (strstr(object->GetTag(), "TargetWater_3") != 0)
		{
			type = kType_Water3;
		}
		else if (strstr(object->GetTag(), "Target_Collect") != 0)
		{
			type = kType_Collect;
		}
		else if (strstr(object->GetTag(), "Target_Checkpoint") != 0)
		{
			type = kType_Checkpoint;
		}
		const float move = strstr(object->GetTag(), "Move") != 0 ? 0.1f : 0.0f;
		if (target.m_pObjectNode.Get() == 0)
		{
			continue;
		}
		unsigned int phantom;
		switch (type)
		{
		case kType_Target2:
		case kType_Air2:
		case kType_Water2:
			phantom = 1;
			break;
		case kType_Target3:
		case kType_Air3:
		case kType_Water3:
			phantom = 2;
			break;
		case kType_Target4:
			phantom = 3;
			break;
		case kType_Target5:
			phantom = 4;
			break;
		case kType_Checkpoint:
		case kType_Finish:
			phantom = 5;
			break;
		default:
			phantom = 0;
			break;
		}
		target.AddCollisionNode(m_numTargets, m_phantomDefinitions[phantom].Get());
		SeInstanceTransformNode* const entity = target.m_pObjectNode.Get();
		entity->SignalDirty();
		entity->m_bLocalChanged = 1;
		SlSimdMath::CopyMatrix(target.m_matrix, entity->m_world);
		target.m_type = type;
		target.m_lap = lap;
		target.m_spawned = 1;
		target.m_moveFlags = 0;
		target.m_moveSpeed = move;
		if (type == kType_Air1 || type == kType_Air2 || type == kType_Air3)
		{
			target.m_popupMax = 8.0f;
		}
		else if (type == kType_Water1 || type == kType_Water2 || type == kType_Water3)
		{
			target.m_popupMax = 4.0f;
		}
		else
		{
			target.m_popupMax = 1.0f;
		}
		target.m_startPosition = entity->m_local.row[3];
		++m_numTargets;
	}
	return 0;
}

// The track's targets, once (with the mode's nodes on): counted in the instance data folder, made,
// then set up from it; the pickups folder of the mode and the weapons folder are shown and the
// race's own pickups hidden.
void Race_GameTypeTargetSmash::SetupTrackTargets()
{
	if (m_nodesOn == 0 || m_targetsSetUp != 0)
	{
		return;
	}
	m_numTargets = 0;
	SePtr<SeInstanceNode> folder(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance("TargetSmash_InstanceData").Get());
	CountTargets(folder);
	m_pTargets = new TargetSmash_Target[m_numTargets];
	m_numTargets = 0;
	SetupTrackTargetsByLap(folder, 0);
	folder = FindTrackFolder("TargetSmash", "TargetSmash_Pickups/");
	if (SeInstanceNode* const pickups = folder.Get())
	{
		pickups->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	folder = SePtr<SeInstanceNode>(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance("TargetSmashWeapons").Get());
	if (SeInstanceNode* const weapons = folder.Get())
	{
		weapons->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	folder = SePtr<SeInstanceNode>(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance("PickUps").Get());
	if (SeInstanceNode* const race = folder.Get())
	{
		race->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	m_targetsSetUp = 1;
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeTargetSmash::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

// The same body as Race_GameTypeItemCollect::Eliminated.
void Race_GameTypeTargetSmash::Eliminated(int racerIndex)
{
	Racer* racer = 0;
	if (RaceHandler::m_ppCar != 0 && racerIndex >= 0 && racerIndex < RaceHandler::m_iNumCarsInRace)
	{
		racer = RaceHandler::m_ppCar[racerIndex];
	}
	racer->m_statusController.SetStatus(::status_Eliminated, kStatusForever);
	racer->m_pGameCamera->SwitchTo(4);
}

void Race_GameTypeTargetSmash::ModeUpdate(float)
{
	if (m_resetPending != 0)
	{
		ResetActual();
	}
	SetGhostMode(m_Setup.m_ghostRacers);
	UpdateTargets();
	SetupTrackTargets();
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
}

// The targets take down their nodes and go, then the phantom definitions are let go.
void Race_GameTypeTargetSmash::ReleaseSceneNodes()
{
	for (unsigned int i = 0; i < m_numTargets; ++i)
	{
		m_pTargets[i].Destroy();
	}
	delete[] m_pTargets;
	for (int i = 0; i < 6; ++i)
	{
		m_phantomDefinitions[i] = 0;
	}
}

// The target smash mode releases its scene nodes; the members and the base mode go after it.

Race_GameTypeTargetSmash::~Race_GameTypeTargetSmash()
{
	ReleaseSceneNodes();
}

// UpdateCurrentPositions: the racers are ranked by their score: each takes its index and score,
// the order is descending and the base ranks them.
void Race_GameTypeTargetSmash::UpdateCurrentPositions(RacePosition* positions)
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
		positions[i].m_key = static_cast<float>(racer->m_pRacerStats->m_score);
	}
	m_sortAscending = 0;
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}
