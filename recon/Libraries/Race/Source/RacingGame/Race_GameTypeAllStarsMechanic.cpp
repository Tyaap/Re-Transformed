#include "AllStarMechanics_WaveObject.h"
#include "Libraries/Race/Source/RaceEventHashes.h"

#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Race_GameTypeAllStarsMechanic.h"
#include "Race_GameTypeTrackBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include <string.h>
#include "GameStringHashes.h"
#include "RaceHandler.h"

#include "Libraries/Race/Source/SuMTRand.h"
#include <stdio.h>
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "cFrontEndManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "Libraries/Race/Source/Race_GameTypePanza.h"
#include "ASMMechanic.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypePanzaEnemy.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Track.h"
#include "AllStarMechanics_WaveSpawner.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "CameraManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeDebugRenderManager.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/World.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SlInput/Common/SlKeyboard.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeFolder.h"
#include "Libraries/Race/Source/Race_GameTypeTargetSmash.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Libraries/Race/Source/Race_GameTypeItemCollect.h"
#include "Libraries/Race/Source/TargetSmash_Target.h"
#include "SeCore/Common/SeClockManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SePtr.h"
#include "RacePosition.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The mechanic all-star mode: a fault is drawn with the game's random number generator from the weights of no
// fault, fault 2, fault 1 and fault 3 out of the given total (-1 past all of them). A racer hitting wave
// object N (0x590 bytes each) is stunned (status 0x80, 2 s) and the object takes behaviour 5. A wave object is
// a trigger (GameTypeRace_Trigger) with a node. MoveToTarget moves it at most the given distance towards a
// point (marking the node's matrix dirty) and returns the step; a bullet flies at 20 m/s at racer 0 facing it
// and, once moving with the track 10 m beyond racer 0 (their dot above 0.2), takes behaviour 5.

int g_AllStarMechanic_Waves = 4;                                      // 0x00B8C124
float g_AllStarMechanic_BulletSpeed = 20.0f;                          // 0x00B8C184  (20)
float g_AllStarMechanic_GhostSpeed = 40.0f;                           // 0x00B8C188
float g_AllStarMechanic_GruntSpeed = 40.0f;                                  // 0x00B8C18C

namespace
{
	const float kStunTime = 2.0f;

	// the race mode events
	// Guessed: the names.
	enum
	{
		kModeEvent_WaveObjectShot = 8,
		kModeEvent_RacerHit = 0x200
	};

	const float kBulletFaceRate = 0.1f;
	const float kBulletLookAhead = 10.0f;
	const float kBulletPassed = 0.2f;

	// Guessed: the names.
	enum
	{
		kASM_NumEvents = 4,
		kASM_NumStages = 4
	};

	const int kNumWaveObjects = 100;
}

// SetupLoadInit reads the mode's tuning ("GameData\AllStarMechanic_Tuning.dat"): the sheet the front end asks
// for (else "AllStarMechanic_Events") with four columns, one per event (0x6C bytes each): the fuel size, fuel
// drain and weapon drop rate, then four stages of break duration (stored as a float), position weighting and
// the steering / vision / weapon / drift breaks.

static const char* SetupSpreadsheet = "GameData\\AllStarMechanic_Tuning.dat";                            // 0x00B8C128  "GameData\\AllStarMechanic_Tuning.dat"

// The wave objects' behaviours. An object (state 1 free, 2 in play) of a type (0 grunt, 1 bullet, 2 ghost)
// runs its behaviour: 0 starts, 1 waits five seconds (its timer) before attacking, 2 attacks (a grunt fires a
// bullet every four seconds, a ghost faster as the waves go on), 3 checks for weapon hits and leaves, 5 leaves.
// Then it moves by type (grunts and ghosts keep ahead of racer 0, at their speeds, and face it). A hit object
// (bit 0 of its flags) slows back down by the half it gained.

// 0x0077AE30: forwards to Race_GameTypeBase::LoadedInit (0x0071D3F0)
void Race_GameTypeAllStarsMechanic::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

void Race_GameTypeAllStarsMechanic::Init()
{
	m_wavesCreated = 0;
	m_spawner.m_pMode = this;
	for (int i = 0; i < kNumWaveObjects; ++i)
	{
		m_waves[i].m_pMode = this;
	}
	Reset();
}

// EnableGameNodes: the base switches the mode's nodes; when they were switched on the mode
// notes that it has to set itself up.
int Race_GameTypeAllStarsMechanic::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_ready = 1;
	}
	return 1;
}

// The racer loses a fault, or all of them (4), and has its controls back.
void ASMMechanic::FixFault(int racer, int fault)
{
	if (fault == kFault_All)
	{
		m_racers[racer].m_given = 0;
		m_racers[racer].m_allTries = 0;
		Racer* const car = RaceHandler::GetCar(racer);
		if (car != 0)
		{
			car->SetEnableDrift(1);
			car->SetReverseSteering(0);
			car->SetEnableWeapons(1);
		}
		return;
	}
	const unsigned int given = m_racers[racer].m_given;
	const unsigned int bit = 1u << fault;
	if ((given & bit) != 0)
	{
		Racer* const car = RaceHandler::GetCar(racer);
		if (car != 0)
		{
			if ((given & (1u << kFault_Drift)) != 0)
			{
				car->SetEnableDrift(1);
			}
			if ((m_racers[racer].m_given & (1u << kFault_Steering)) != 0)
			{
				car->SetReverseSteering(0);
			}
			if ((m_racers[racer].m_given & (1u << kFault_Steering)) != 0)
			{
				car->SetEnableWeapons(1);
			}
		}
		m_racers[racer].m_given &= ~bit;
		m_racers[racer].m_tries[fault] = 0;
	}
}

void ASMMechanic::ResetAll()
{
	m_current = 0;
	for (int i = 0; i < 10; ++i)
	{
		m_racers[i].m_given = 0;
		m_racers[i].m_allTries = 0;
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			racer->SetEnableDrift(1);
			racer->SetReverseSteering(0);
			racer->SetEnableWeapons(1);
		}
	}
	m_order.m_packed = 0x2030100;
	m_selectedFault = kFault_Drift;
}

void Race_GameTypeAllStarsMechanic::ClearCounters()
{
	m_counters[0][3] = 0;
	m_counters[0][0] = 0;
	m_counters[1][3] = 0;
	m_counters[0][2] = 0;
	m_counters[2][3] = 0;
	m_counters[0][1] = 0;
	m_counters[3][3] = 0;
	m_counters[0][4] = 0;
	m_counters[4][3] = 0;
	m_counters[1][0] = 0;
	m_counters[5][3] = 0;
	m_counters[1][2] = 0;
	m_counters[6][3] = 0;
	m_counters[1][1] = 0;
	m_counters[7][3] = 0;
	m_counters[1][4] = 0;
	m_counters[2][0] = 0;
	m_counters[2][2] = 0;
	m_counters[2][1] = 0;
	m_counters[2][4] = 0;
	m_counters[3][0] = 0;
	m_counters[3][2] = 0;
	m_counters[3][1] = 0;
	m_counters[3][4] = 0;
	m_counters[4][0] = 0;
	m_counters[4][2] = 0;
	m_counters[4][1] = 0;
	m_counters[4][4] = 0;
	m_counters[5][0] = 0;
	m_counters[5][2] = 0;
	m_counters[5][1] = 0;
	m_counters[5][4] = 0;
	m_counters[6][0] = 0;
	m_counters[6][2] = 0;
	m_counters[6][1] = 0;
	m_counters[6][4] = 0;
	m_counters[7][0] = 0;
	m_counters[7][2] = 0;
	m_counters[7][1] = 0;
	m_counters[7][4] = 0;
}

// The pool of wave objects: free ones are taken and given a model (under the track's effects node) and
// a phantom. The phantom's definition and message are the same for each kind.

int Race_GameTypeAllStarsMechanic::FindFreeObject()
{
	for (unsigned int i = 0; i < 100; ++i)
	{
		if (m_waves[i].m_playState == AllStarMechanics_WaveObject::kWaveState_Unused)
		{
			return i;
		}
	}
	return -1;
}

unsigned int __stdcall AllStarMechanics_SetupWavePhantom(AllStarMechanics_WaveObject* waves, int index, const char* name)
{
	unsigned int definition = 0;
	unsigned int message = 0;
	if (_stricmp(name, "Panza_Grunt") == 0)
	{
		definition = SlStringIdHash<20>::Calc("PanzaTriggerPhantom", kFnvOffsetBasis);
		message = HASH_Checkpoint;
	}
	if (_stricmp(name, "Panza_Bullet") == 0)
	{
		definition = SlStringIdHash<20>::Calc("PanzaTriggerPhantom", kFnvOffsetBasis);
		message = HASH_Checkpoint;
	}
	if (_stricmp(name, "Panza_Ghost") == 0)
	{
		definition = SlStringIdHash<20>::Calc("PanzaTriggerPhantom", kFnvOffsetBasis);
		message = HASH_Checkpoint;
	}
	waves[index].SetupPhantom(index, definition, message, 0, 0);
	return definition;
}

// every fault of every car is gone (fault 5), else the given (or the current racer's chosen) one
void Race_GameTypeAllStarsMechanic::ClearFaults(int fault)
{
	if (fault == ASMMechanic::kFault_AllRacers)
	{
		for (int i = 0; i < 10; ++i)
		{
			m_faults.m_racers[i].m_given = 0;
			m_faults.m_racers[i].m_allTries = 0;
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				racer->SetEnableDrift(1);
				racer->SetReverseSteering(0);
				racer->SetEnableWeapons(1);
			}
		}
		return;
	}
	const int racer = m_faults.GetMechanicRacerID(m_faults.GetMechanicRacerIndex());
	if (fault == ASMMechanic::kFault_None)
	{
		m_faults.FixFault(racer, m_faults.m_selectedFault);
	}
	else
	{
		m_faults.FixFault(racer, fault);
	}
}

// FaceTarget: the object is put at the target, turned to look along the line from its node's
// position to the target (or back along it when asked): the side is that direction x world up,
// the up side x direction, each normalised and all three scaled by the object's scale.
// The rate is not used on PC.
void AllStarMechanics_WaveObject::FaceTarget(SlSimdMath::SlVector4& target, float, bool away)
{
	using namespace SlSimdMath;
	SlMatrix4A matrix;
	CopyMatrix(matrix.AsMatrix4(), GetNode()->m_local);
	SlVec direction = SlVec(target) - matrix.r3;
	if (away)
	{
		direction = SlVec::Zero() - direction;
	}
	const SlVec side = Cross3(direction, SlVec(cYAxis));
	const SlVec up = Cross3(side, direction);
	const float scale = m_speed;
	Multiply(SlMat(SlVec(scale, 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale, 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale, 0.0f), SlVec(cWAxis)),
		SlMat(Normalise3(side), Normalise3(up), Normalise3(direction), SlVec(target)))
		.Store(matrix);
	SetObjectMatrix(matrix.AsMatrix4());
}

// GetTargetAhead: the point on the track the given distance beyond the first racer (or the racer itself when
// there is no track there), moved across the track by the offset swayed by a sine of the race time with the
// wave's place in the waves (a full turn over all of them) times the sway. The track frame (up, across,
// along) is applied to the identity turned by the same angle.

SlSimdMath::SlVector4 AllStarMechanics_WaveObject::GetTargetAhead(float ahead, float offset, float sway)
{
	using namespace SlSimdMath;
	Racer* const racer = RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0 ? 0 : *RaceHandler::m_ppCar;
	SlVector4 result = racer->GetPhysPosition();
	SlSimdMath::SlVector4& out = result;
	NavRacingLineLocation location;
	SlVector4 beyond;
	if (m_pMode->GetTrackBeyondRacer(0, ahead, location, beyond))
	{
		out = beyond;
	}
	SlVector4 up;
	SlVector4 across;
	SlVector4 along;
	location.GetTrackSide(&up);
	location.GetTrackUp(&across);
	location.GetTrackDir(&along);
	const SlMat basis(SlVec(up), SlVec(across), SlVec(along), SlVec(0.0f, 0.0f, 0.0f, 1.0f));
	SlMatrix4 local;
	SlMat::Identity().Store(local);
	const float waves = static_cast<float>(static_cast<unsigned int>(g_AllStarMechanic_Waves));
	const float place = static_cast<float>(m_place);
	const float angle = place * (6.28f / (waves - 1.0f)) + RaceHandler::m_RaceTime.m_fTime;
	SlMatrix_RotateLocalZ(local, angle);
	offset = sinf(RaceHandler::m_RaceTime.m_fTime) * sway + offset;
	const SlMat frame(Transform(SlVec(local.row[0]), basis), Transform(SlVec(local.row[1]), basis), Transform(SlVec(local.row[2]), basis),
		Transform(SlVec(local.row[3]), basis));
	(TransformPoint(SlVec(0.0f, offset, 0.0f, 0.0f), frame) + SlVec(out)).Store(out);
	return result;
}

// StartSetupLoad reloads the tuning file when it exists.
void Race_GameTypeAllStarsMechanic::StartSetupLoad()
{
	if (ResourceManager::FileExists(SlStringT<char>(SetupSpreadsheet)))
	{
		Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
	}
}

void Race_GameTypeAllStarsMechanic::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheet));
	if (data == 0)
	{
		return;
	}
	excel.InitHashes();
	excel.m_base = static_cast<ExcelDataHeader*>(data);
	excel.FixupData();
	const char* sheetName = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheetName == 0)
	{
		sheetName = "AllStarMechanic_Events";
	}
	Worksheet* const sheet = excel.GetWorksheet(sheetName);
	if (sheet == 0 || sheet->m_columnCount != static_cast<unsigned int>(kASM_NumEvents))
	{
		return;
	}
	char name[0x80];
	for (int event = 0; event < kASM_NumEvents; ++event)
	{
		Column* const column = sheet->GetColumnByIndex(static_cast<unsigned int>(event));
		if (column == 0)
		{
			continue;
		}
		AllStarMechanicEvent* const block = &m_events[event];
		block->m_fuelSize = column->GetInt("Fuel_size", 0);
		block->m_fuelDrain = column->GetInt("Fuel_drain", 0);
		block->m_weaponDropRate = column->GetInt("Weapon_drop_rate", 0);
		for (int stage = 1; stage <= kASM_NumStages; ++stage)
		{
			AllStarMechanicStage* const record = &block->m_stages[stage - 1];
			sprintf(name, "Stage_%d_breaks_duration", stage);
			record->m_breaksDuration = static_cast<float>(column->GetInt(name, 0));
			sprintf(name, "Stage_%d_position_weighting", stage);
			record->m_positionWeighting = column->GetInt(name, 0);
			sprintf(name, "Stage_%d_steering_breaks", stage);
			record->m_steeringBreaks = column->GetInt(name, 0);
			sprintf(name, "Stage_%d_vision_breaks", stage);
			record->m_visionBreaks = column->GetInt(name, 0);
			sprintf(name, "Stage_%d_weapon_breaks", stage);
			record->m_weaponBreaks = column->GetInt(name, 0);
			sprintf(name, "Stage_%d_drift_breaks", stage);
			record->m_driftBreaks = column->GetInt(name, 0);
		}
	}
}

// The mode: the score pop-ups, the wave spawner and the hundred wave objects (their constructor is the same
// code as Panza_WaveObject's), the waves not created yet; the spawner and every wave belong to the mode; then
// a reset.
Race_GameTypeAllStarsMechanic::Race_GameTypeAllStarsMechanic()
{
	m_wavesCreated = 0;
	m_spawner.m_pMode = this;
	for (int i = 0; i < 100; ++i)
	{
		m_waves[i].m_pMode = this;
	}
	static_cast<Race_GameTypeTrackBase*>(this)->Reset(); // a virtual call
}

// 0x007A2F70 folded into Race_GameTypeTargetSmash::UpdateCurrentPositions on PC (identical code)
void Race_GameTypeAllStarsMechanic::UpdateCurrentPositions(RacePosition* positions)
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

void Race_GameTypeAllStarsMechanic::Reset()
{
	m_ready = 0;
	m_gameOverSent = 0;
	m_random.Seed(1234);
	ClearCounters();
	m_faults.ResetAll();
	m_faults.m_current = 0;
	m_unknown236C4 = 0;
}

int ASMMechanic::AddDamage(int racer, bool force, unsigned int fault)
{
	unsigned int& mask = m_racers[racer].m_given;
	if (fault == 0xFFFFFFFF)
	{
		const unsigned int current = mask;
		int count = (current & (1u << kFault_Drift)) != 0;
		if ((current & (1u << kFault_View)) != 0)
		{
			++count;
		}
		if ((current & (1u << kFault_Steering)) != 0)
		{
			++count;
		}
		if ((current & (1u << kFault_Weapons)) != 0)
		{
			++count;
		}
		int free = kNumFaults - count;
		if (free == 0)
		{
			return -1;
		}
		int pick = free <= 1 ? 0 : static_cast<int>(RandGame.genrand_u32() % static_cast<unsigned int>(free));
		unsigned int i = 0;
		do
		{
			if ((mask & (1u << i)) == 0)
			{
				--pick;
			}
			fault = i;
			if (pick < 0)
			{
				break;
			}
			++i;
			fault = 0;
		} while (i < kNumFaults);
	}
	const unsigned int bit = 1u << fault;
	if ((mask & bit) == 0)
	{
		unsigned char& tries = m_racers[racer].m_tries[fault];
		++tries;
		if (force || tries > 4)
		{
			tries = 0;
			mask |= bit;
			return static_cast<int>(fault);
		}
	}
	return -1;
}

int Race_GameTypeAllStarsMechanic::GetProbableRacer()
{
	unsigned int place = RandGame.genrand_u32() % static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	if (static_cast<int>(place) >= m_settings.m_positionWeighting)
	{
		place -= m_settings.m_positionWeighting;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer->m_pRacerStats->m_position == static_cast<int>(place))
		{
			return i;
		}
	}
	return 0;
}

int Race_GameTypeAllStarsMechanic::GetProbableFault(int total)
{
	unsigned int value = RandGame.genrand_u32();
	const int draw = static_cast<int>(value % static_cast<unsigned int>(total));
	int limit = m_settings.m_driftBreaks;
	if (draw < limit)
	{
		return ASMMechanic::kFault_Drift;
	}
	limit += m_settings.m_steeringBreaks;
	if (draw < limit)
	{
		return ASMMechanic::kFault_Steering;
	}
	limit += m_settings.m_visionBreaks;
	if (draw < limit)
	{
		return ASMMechanic::kFault_View;
	}
	return draw < m_settings.m_weaponBreaks + limit ? ASMMechanic::kFault_Weapons : ASMMechanic::kFault_None;
}

void Race_GameTypeAllStarsMechanic::DamageRacer(int racer, unsigned int fault)
{
	if (racer < 0)
	{
		racer = m_faults.GetMechanicRacerID(m_faults.GetMechanicRacerIndex());
	}
	const int given = m_faults.AddDamage(racer, true, fault);
	Racer* const car = RaceHandler::GetCar(racer);
	if (car != 0)
	{
		switch (given)
		{
		case ASMMechanic::kFault_Drift:
			car->SetEnableDrift(0);
			break;
		case ASMMechanic::kFault_Steering:
			car->SetReverseSteering(1);
			break;
		case ASMMechanic::kFault_Weapons:
			car->SetEnableWeapons(0);
			break;
		}
	}
}

int Race_GameTypeAllStarsMechanic::FindInactiveObject(unsigned int type)
{
	for (unsigned int i = 0; i < 100; ++i)
	{
		if (m_waves[i].m_playState == AllStarMechanics_WaveObject::kWaveState_Inactive && static_cast<unsigned int>(m_waves[i].m_type) == type)
		{
			return i;
		}
	}
	return -1;
}

void AllStarMechanics_WaveObject::OnCreate()
{
	SeNodeBase* const node = GetNode();
	m_timer = 0.0f;
	m_speed = 2.0f;
	m_behaviour = kBehaviour_Start;
	m_playState = kWaveState_InPlay;
	m_visible = 1;
	m_hideDelay = 0;
	m_hitFlags = 0;
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender, 0);
	}
	const AllStarsWaveType type = m_type;
	m_unknown57C = 0;
	switch (type)
	{
	case AllStarsWaveType_Grunt:
		m_speed = 1.0f;
		break;
	case AllStarsWaveType_Bullet:
		m_speed = 2.0f;
		break;
	case AllStarsWaveType_Ghost:
		m_speed = 8.0f;
		m_unknown57C = (g_AllStarMechanic_Waves * 5 + 0x14) * 2;
		break;
	}
}

void AllStarMechanics_WaveObject::Deactivate(float)
{
	if (m_hideDelay != 0)
	{
		--m_hideDelay;
		return;
	}
	SeNodeBase* const node = GetNode();
	if (node != 0 && m_visible != 0)
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		m_visible = 0;
	}
	m_playState = kWaveState_Inactive;
	m_behaviour = kBehaviour_Inactive;
}

void AllStarMechanics_WaveObject::CheckHitByWeapon()
{
	TriggerPhantomInstanceNode* const phantom = m_phantom.Get();
	if (phantom == 0 || (phantom->m_racerHitMask & TriggerPhantomInstanceNode::kHitMask_Weapons) == 0)
	{
		return;
	}
	const int index = m_pMode->GetRacerLaunchedWeapon(phantom);
	if (index < 0)
	{
		return;
	}
	Racer* const racer = RaceHandler::GetCar(index);
	if (racer == 0)
	{
		return;
	}
	if (racer->IsLocallyControlled())
	{
		RaceHandler::RaceEventInterface(racer->m_index, ::kRaceEvent_BarrierShot, phantom->m_linkUids[0], phantom);
	}
}

void AllStarMechanics_WaveObject::SetBehaviour(int behaviour)
{
	using namespace SlSimdMath;
	const int current = m_behaviour;
	if (current == behaviour)
	{
		return;
	}
	switch (behaviour)
	{
	case kBehaviour_Leave:
		if (current != kBehaviour_Start && current != kBehaviour_Wait && current != kBehaviour_Attack)
		{
			return;
		}
		break;
	case kBehaviour_Hit:
		if ((m_hitFlags & 1) != 0)
		{
			return;
		}
		{
			SlMatrix4A matrix;
			CopyMatrix(matrix, GetNode()->m_world);
			m_pMode->AddPopupScore(matrix.r3, 10);
		}
		m_hitFlags |= 1;
		m_speed = m_speed * 1.5f;
		return;
	case kBehaviour_Done:
		m_hideDelay = 4;
		if (GetNode() != 0 && m_visible != 0)
		{
			SlMatrix4R impact = SlMatrix4R::At(&GetNode()->m_world);
			m_pMode->InstanceParticles(const_cast<char*>("SeDefinitionParticleSystem_Homing_Impact_01"), impact.AsMatrix4(), 0);
			SlMatrix4A identity;
			SlMat::IdentityRows().Store(identity);
			SetObjectMatrix(identity.AsMatrix4());
			SeNodeBase* const shown = GetNode();
			shown->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		}
		break;
	}
	m_behaviour = behaviour;
}

void AllStarMechanics_WaveObject::FightGrunt(float dt)
{
	CheckHitByWeapon();
	const float timer = dt + m_timer;
	m_timer = timer;
	if (timer > 4.0f)
	{
		m_timer = -4.0f;
		const int index = m_pMode->FindInactiveObject(AllStarsWaveType_Bullet);
		if (index >= 0)
		{
			AllStarMechanics_WaveObject* const bullet = &m_pMode->m_waves[index];
			SlSimdMath::SlMatrix4 matrix = GetNode()->m_world;
			bullet->OnCreate();
			bullet->m_place = 0;
			bullet->SetObjectMatrix(matrix);
		}
	}
}

void AllStarMechanics_WaveObject::FightGhost(float dt)
{
	CheckHitByWeapon();
	const float timer = dt + m_timer;
	m_timer = timer;
	float waves = static_cast<float>(static_cast<unsigned int>(g_AllStarMechanic_Waves));
	if (waves > 10.0f)
	{
		waves = 10.0f;
	}
	if (1.0f - waves * 0.06666666666666667 < timer)
	{
		m_timer = 0.0f;
		const int index = m_pMode->FindInactiveObject(AllStarsWaveType_Bullet);
		if (index >= 0)
		{
			AllStarMechanics_WaveObject* const bullet = &m_pMode->m_waves[index];
			SlSimdMath::SlMatrix4 matrix = GetNode()->m_world;
			bullet->OnCreate();
			bullet->m_place = 0;
			bullet->SetObjectMatrix(matrix);
		}
	}
}

// RaceEventInterface: for a racer that exists, the mode's events: 0x4A13DADF and 0x68982E18 are passed on to
// the network (mode events 8 and 0x200 with the value); 0x8CD52F25 picks the racer a random fault and applies
// it (no drift, hit by a weapon, or no weapons); 0x8EC0DABB starts the mode over: the faults, the time and the
// count cleared and the difficulty's settings (up to 2; 0x6C bytes each) taken, with their total.
void Race_GameTypeAllStarsMechanic::RaceEventInterface(int racer, int event, int value, void*)
{
	if (RaceHandler::m_ppCar == 0 || racer < 0 || racer >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[racer] == 0)
	{
		return;
	}
	const unsigned int id = static_cast<unsigned int>(event);
	if (id == ::kRaceEvent_BarrierShot)
	{
		SendNetMessage_RaceModeEvent(racer, kModeEvent_WaveObjectShot, value, 0);
		return;
	}
	if (id == ::kRaceEvent_WeaponHit)
	{
		const int given = m_faults.AddDamage(racer, true, 0xFFFFFFFF);
		Racer* const car = RaceHandler::GetCar(racer);
		if (car != 0)
		{
			switch (given)
			{
			case ASMMechanic::kFault_Drift:
				car->SetEnableDrift(0);
				return;
			case ASMMechanic::kFault_Steering:
				car->SetReverseSteering(1);
				return;
			case ASMMechanic::kFault_Weapons:
				car->SetEnableWeapons(0);
				return;
			}
		}
		return;
	}
	if (id == HASH_StartRace)
	{
		m_faults.m_current = 0;
		m_time = 0.0f;
		m_stageIndex = 0;
		const int difficulty = g_GameConfig.m_aiDifficulty < 3 ? g_GameConfig.m_aiDifficulty : 0;
		m_settings = m_events[difficulty].m_stages[0];
		m_totalBreaks = m_settings.m_driftBreaks + m_settings.m_weaponBreaks + m_settings.m_visionBreaks + m_settings.m_steeringBreaks;
		return;
	}
	if (id == HASH_Checkpoint)
	{
		SendNetMessage_RaceModeEvent(racer, kModeEvent_RacerHit, value, 0);
	}
}

void Race_GameTypeAllStarsMechanic::WaveObjectHitByWeapon(int, int index)
{
	AllStarMechanics_WaveObject* const wave = &m_waves[index];
	if (wave->m_behaviour != AllStarMechanics_WaveObject::kBehaviour_Hit && (wave->m_hitFlags & 1) == 0)
	{
		SlSimdMath::SlMatrix4 matrix = wave->GetNode()->m_world;
		wave->m_pMode->AddPopupScore(matrix.row[3], 10);
		wave->m_hitFlags |= 1;
		wave->m_speed = wave->m_speed * 1.5f;
	}
}

void Race_GameTypeAllStarsMechanic::RacerHitCollision(int racer, int object)
{
	RaceHandler::GetCar(racer)->m_statusController.SetStatus(::status_SpinOut, kStunTime);
	m_waves[object].SetBehaviour(AllStarMechanics_WaveObject::kBehaviour_Done);
}

// The debug view of the faults, one corner of the screen per racer in the order: a black square over the racer's
// view if it has fault 2 (its view is blacked out), its name, and each fault's name, red if the racer has it and
// otherwise green; the racer and fault being chosen are blue, or magenta if it has that fault.

void Race_GameTypeAllStarsMechanic::DebugDrawScores()
{
	static const char* faultnames[4] = { "Drift    ", "View    ", "Steering ", "Weapons " };  // 0x00B8C174
	for (signed char slot = 0; slot < 4; ++slot)
	{
		const int racer = m_faults.m_order.m_racers[slot];
		if (racer < 0)
		{
			continue;
		}
		if ((m_faults.m_racers[racer].m_given & (1u <<ASMMechanic::kFault_View)) != 0)
		{
			const float screenX[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
			const float screenY[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
			const SlColourRGBA black = SlColourStatic<SlColourRGBA>::BLACK;
			Racer* const car = (RaceHandler::m_ppCar != 0 && racer < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[racer] : 0;
			if (car != 0)
			{
				const SePtr<SeWindowNode > window(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(car).Get());
				if (window.Get() != 0)
				{
					const Se_TRect<float> rect(screenX[slot] * 260.0f, screenY[slot] * 256.0f, 260.0f, 256.0f);
					SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Rect2D(rect, black);
				}
			}
		}
		const float cornerX[4] = { 0.0f, 9.0f, 9.0f, 0.0f };
		const float cornerY[4] = { 0.0f, 0.0f, 9.0f, 9.0f };
		SlColourRGBA colour = SlColourStatic<SlColourRGBA>::YELLOW;
		const float x = cornerX[slot] * 32.0f + 32.0f;
		float y = cornerY[slot] * 32.0f + 33.0f;
		char text[260];
		sprintf(text, "Racer:%d", racer + 1);
		const SlSimdMath::SlVector4 namePosition = SlSimdMath::SlVec(x, y, 0.0f, 0.0f);
		SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(namePosition, text, colour, 5, 2.0f, 2.0f);
		for (int fault = ASMMechanic::kFault_Drift; fault <ASMMechanic::kNumFaults; ++fault)
		{
			y = y + 20.0f;
			colour = SlColourStatic<SlColourRGBA>::GREEN;
			sprintf(text, "%s ", faultnames[fault]);
			if ((m_faults.m_racers[racer].m_given & (1 << fault)) != 0)
			{
				colour = SlColourStatic<SlColourRGBA>::RED;
			}
			if (slot == m_faults.m_current && fault == m_faults.m_selectedFault)
			{
				if (colour.m_packed == SlColourStatic<SlColourRGBA>::RED.m_packed)
				{
					colour = SlColourStatic<SlColourRGBA>::MAGENTA;
				}
				else
				{
					colour = SlColourStatic<SlColourRGBA>::BLUE;
				}
			}
			const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(x, y, 0.0f, 0.0f);
			SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(position, text, colour, 5, 2.0f, 2.0f);
		}
	}
}

// Debug keys of the first keyboard: choose the racer and the fault (the arrows wrap around the four
// of each, or a number key takes the racer directly), mend one of the racer's faults, give a fault
// to a racer at random, mend the chosen fault, or start the mending of all.

void Race_GameTypeAllStarsMechanic::UpdateControls()
{
	if (g_pKeyboardDevices->empty())
	{
		return;
	}
	const SlKeyboard* const keyboard = static_cast<const SlKeyboard*>((*g_pKeyboardDevices)[0]);
	if (keyboard == 0)
	{
		return;
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_Left) != 0)
	{
		--m_faults.m_current;
		if (m_faults.m_current < 0)
		{
			m_faults.m_current = 3;
		}
		else if (m_faults.m_current > 3)
		{
			m_faults.m_current = 0;
		}
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_Right) != 0)
	{
		++m_faults.m_current;
		if (m_faults.m_current < 0)
		{
			m_faults.m_current = 3;
		}
		else if (m_faults.m_current > 3)
		{
			m_faults.m_current = 0;
		}
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_Up) != 0)
	{
		if (--m_faults.m_selectedFault <ASMMechanic::kFault_Drift)
		{
			m_faults.m_selectedFault = ASMMechanic::kFault_Weapons;
		}
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_Down) != 0)
	{
		if (++m_faults.m_selectedFault > ASMMechanic::kFault_Weapons)
		{
			m_faults.m_selectedFault = ASMMechanic::kFault_Drift;
		}
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_H) != 0)
	{
		m_faults.m_current = 0;
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_J) != 0)
	{
		m_faults.m_current = 1;
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_K) != 0)
	{
		m_faults.m_current = 2;
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_L) != 0)
	{
		m_faults.m_current = 3;
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_Z) != 0)
	{
		m_faults.FixFault(m_faults.GetMechanicRacerID(m_faults.GetMechanicRacerIndex()), ASMMechanic::kFault_Drift);
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_X) != 0)
	{
		m_faults.FixFault(m_faults.GetMechanicRacerID(m_faults.GetMechanicRacerIndex()), ASMMechanic::kFault_View);
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_C) != 0)
	{
		m_faults.FixFault(m_faults.GetMechanicRacerID(m_faults.GetMechanicRacerIndex()), ASMMechanic::kFault_Steering);
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_V) != 0)
	{
		m_faults.FixFault(m_faults.GetMechanicRacerID(m_faults.GetMechanicRacerIndex()), ASMMechanic::kFault_Weapons);
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_Backspace) != 0)
	{
		DamageRacer(-1, m_faults.m_selectedFault);
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_Return) != 0)
	{
		m_faults.FixFault(m_faults.GetMechanicRacerID(m_faults.GetMechanicRacerIndex()), m_faults.m_selectedFault);
	}
	if (keyboard->GetKeyPressed(0, ::kSlKey_Space) != 0)
	{
		ClearFaults(ASMMechanic::kFault_AllRacers);
	}
}

void Race_GameTypeAllStarsMechanic::OnNetMessage_RaceModeEvent(int racer, int event, int data, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		m_gameOverSent = 1;
		break;
	case kModeEvent_WaveObjectShot:
		WaveObjectHitByWeapon(racer, data);
		break;
	case kModeEvent_RacerHit:
		RacerHitCollision(racer, data);
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, data, extra);
}

// The wave objects' definitions, by the names the waves use. Only the pointer is returned: the
// entity manager keeps its own reference.
SeDefinitionNode* Race_GameTypeAllStarsMechanic::GetEntityDefinitionForType(const char* name)
{
	const char* path = 0;
	if (_stricmp(name, "Panza_Grunt") == 0)
	{
		path = "assets/default/levels/skysanctuary/scenes/flighteggrobo_entity.mb:se_entity_root_flighteggrobo.model";
	}
	if (_stricmp(name, "Panza_Bullet") == 0)
	{
		path = "assets/default/gamemodes/scenes/heart_entity.mb:se_entity_root_heart.model";
	}
	if (_stricmp(name, "Panza_Ghost") == 0)
	{
		path = "assets/default/gamemodes/scenes/genericghost_entity.mb:se_entity_root_genericghost.model";
	}
	if (path == 0)
	{
		return 0;
	}
	return SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(path).Get();
}

// On this track the targets go and the pickups come: the target folder hidden, the pickup folder
// and the weapons instance shown, and the instance with the hash below hidden.

void Race_GameTypeAllStarsMechanic::SetupTrackTargetsByFolder(const char* trackName)
{
	const SePtr<SeInstanceNode > targets = FindTrackFolder(trackName, "Targets/");
	if (targets.Get() != 0)
	{
		targets.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	const SePtr<SeInstanceNode > pickups = FindTrackFolder(trackName, "TargetSmash_Pickups/");
	if (pickups.Get() != 0)
	{
		pickups.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	const SePtr<SeInstanceNode > weapons = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(SlStringIdHash<19>::Calc("TargetSmashWeapons", kFnvOffsetBasis));
	if (weapons.Get() != 0)
	{
		weapons.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	const SePtr<SeInstanceNode > hidden = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(0x63867D3C);    // FNV "PickUps"
	if (hidden.Get() != 0)
	{
		hidden.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

void Race_GameTypeAllStarsMechanic::InitBullets()
{
	SeDefinitionNode* const definition = GetEntityDefinitionForType("Panza_Bullet");
	if (definition == 0)
	{
		return;
	}
	for (int i = 0; i < 32; ++i)
	{
		const int index = FindFreeObject();
		if (index < 0)
		{
			continue;
		}
		m_waves[index].m_node = definition->Instance(0, RaceHandler::m_pTrack->m_pEffectsNode, 0);
		if (m_waves[index].m_node.Get() == 0)
		{
			continue;
		}
		AllStarMechanics_SetupWavePhantom(m_waves, index, "Panza_Bullet");
		const SlSimdMath::SlMat identity = SlSimdMath::SlMat::Identity();
		identity.Store(m_waves[index].m_matrix);
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_waves[index].m_node.Get());
		if (node != 0)
		{
			node->SignalDirty();
			node->m_bLocalChanged = 1;
			identity.Store(node->m_local);
		}
		m_waves[index].m_node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		m_waves[index].m_playState |= AllStarMechanics_WaveObject::kWaveState_Inactive;
		m_waves[index].m_poolDelay = 0;
		m_waves[index].m_unknown373 = 1;
		m_waves[index].m_type = AllStarsWaveType_Bullet;
	}
}

void Race_GameTypeAllStarsMechanic::InitGrunts()
{
	SeDefinitionNode* const definition = GetEntityDefinitionForType("Panza_Grunt");
	if (definition == 0)
	{
		return;
	}
	for (int i = 0; i < 26; ++i)
	{
		const int index = FindFreeObject();
		if (index < 0)
		{
			continue;
		}
		m_waves[index].m_node = definition->Instance(0, RaceHandler::m_pTrack->m_pEffectsNode, 1);
		if (m_waves[index].m_node.Get() == 0)
		{
			continue;
		}
		AllStarMechanics_SetupWavePhantom(m_waves, index, "Panza_Grunt");
		const SlSimdMath::SlMat identity = SlSimdMath::SlMat::Identity();
		identity.Store(m_waves[index].m_matrix);
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_waves[index].m_node.Get());
		if (node != 0)
		{
			node->SignalDirty();
			node->m_bLocalChanged = 1;
			identity.Store(node->m_local);
		}
		m_waves[index].m_node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		m_waves[index].m_playState |= AllStarMechanics_WaveObject::kWaveState_Inactive;
		m_waves[index].m_poolDelay = 0;
		m_waves[index].m_unknown373 = 1;
		m_waves[index].m_type = AllStarsWaveType_Grunt;
	}
}

void Race_GameTypeAllStarsMechanic::InitGhosts()
{
	SeDefinitionNode* const definition = GetEntityDefinitionForType("Panza_Ghost");
	if (definition == 0)
	{
		return;
	}
	for (int i = 0; i < 4; ++i)
	{
		const int index = FindFreeObject();
		if (index < 0)
		{
			continue;
		}
		m_waves[index].m_node = definition->Instance(0, RaceHandler::m_pTrack->m_pEffectsNode, 1);
		if (m_waves[index].m_node.Get() == 0)
		{
			continue;
		}
		AllStarMechanics_SetupWavePhantom(m_waves, index, "Panza_Ghost");
		const SlSimdMath::SlMat identity = SlSimdMath::SlMat::Identity();
		identity.Store(m_waves[index].m_matrix);
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_waves[index].m_node.Get());
		if (node != 0)
		{
			node->SignalDirty();
			node->m_bLocalChanged = 1;
			identity.Store(node->m_local);
		}
		m_waves[index].m_node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		m_waves[index].m_playState |= AllStarMechanics_WaveObject::kWaveState_Inactive;
		m_waves[index].m_poolDelay = 0;
		m_waves[index].m_unknown373 = 1;
		m_waves[index].m_type = AllStarsWaveType_Ghost;
	}
}

bool AllStarMechanics_WaveSpawner::SpawnWave(unsigned int place)
{
	Race_GameTypeAllStarsMechanic* const mode = m_pMode;
	int index = -1;
	if (mode != 0)
	{
		for (unsigned int i = 0; i < 100; ++i)
		{
			const AllStarMechanics_WaveObject& wave = mode->m_waves[i];
			if (wave.m_playState == AllStarMechanics_WaveObject::kWaveState_Inactive && wave.m_type == m_waveType)
			{
				index = i;
				break;
			}
		}
	}
	if (index < 0)
	{
		return false;
	}
	AllStarMechanics_WaveObject* const wave = &mode->m_waves[index];
	wave->OnCreate();
	wave->m_place = place;
	wave->SetObjectMatrix(m_matrix);
	return true;
}

void AllStarMechanics_WaveSpawner::Update(float dt)
{
	switch (m_state)
	{
	case State_Start:
		m_state = State_Spawning;
		break;
	case State_Spawning:
		if (m_spawned >= m_total)
		{
			++g_AllStarMechanic_Waves;
			m_state = State_Done;
			break;
		}
		m_timer += dt;
		if (m_interval <= m_timer)
		{
			m_timer = 0.0f;
			SpawnWave(m_spawned);
			++m_spawned;
		}
		break;
	}
}

int Race_GameTypeAllStarsMechanic::GetClass()
{
	return g_GameConfig.m_aiDifficulty < 3 ? g_GameConfig.m_aiDifficulty : 0;
}

void Race_GameTypeAllStarsMechanic::SetupTrackObjects()
{
	if (m_ready != 0 && m_wavesCreated == 0)
	{
		SetupTrackTargetsByFolder("Panza1");
		InitGrunts();
		InitBullets();
		InitGhosts();
		m_wavesCreated = 1;
	}
}

SlSimdMath::SlVector4 AllStarMechanics_WaveObject::MoveToTarget(SlSimdMath::SlVector4& target, float maxStep)
{
	using namespace SlSimdMath;
	SeInstanceTransformNode* const node = GetNode();
	SlMatrix4R matrix;
	CopyMatrix(matrix.AsMatrix4(), node->m_local);
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	const SlVec at(&node->m_local.row[3].X());
	const SlVec d = SlVec(target) - at;
	const SlVec squared = d * d;
	const float distance = Sqrt(Sum3(squared)).X();
	if (distance < maxStep)
	{
		maxStep = distance;
	}
	const SlVector4 step = SplatX(InvLength(Sum3(squared))) * d * SlVec::Splat(maxStep);
	SlVector4 position = SlVec(step) + at;
	position.W() = 1.0f;
	SlSimdMath::SlVec(position).Store(matrix.row[3]);
	SetObjectMatrix(matrix.AsMatrix4());
	return step;
}

void AllStarMechanics_WaveObject::MoveBullet(float dt)
{
	Racer* const first = (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0) ? 0 : RaceHandler::m_ppCar[0];
	SlSimdMath::SlVector4 target;
	target = first->GetPhysPosition();
	const SlSimdMath::SlVector4 step = MoveToTarget(target, g_AllStarMechanic_BulletSpeed * dt);
	FaceTarget(target, kBulletFaceRate, false);
	NavRacingLineLocation location;
	SlSimdMath::SlVector4 beyond;
	if (!m_pMode->GetTrackBeyondRacer(0, kBulletLookAhead, location, beyond))
	{
		return;
	}
	SlSimdMath::SlVector4 dir;
	location.GetTrackDir(&dir);
	if (SlSimdMath::Dot3(SlSimdMath::SlVec(dir), SlSimdMath::SlVec(step)).X() > kBulletPassed)
	{
		SetBehaviour(kBehaviour_Done);
	}
}

void AllStarMechanics_WaveObject::MoveGhost(float dt)
{
	float offset = static_cast<float>(static_cast<unsigned int>(g_AllStarMechanic_Waves)) + static_cast<float>(static_cast<unsigned int>(g_AllStarMechanic_Waves));
	if (offset > 40.0f)
	{
		offset = 40.0f;
	}
	SlSimdMath::SlVector4 target = GetTargetAhead(100.0f, offset + 10.0f, offset + 10.0f);
	MoveToTarget(target, g_AllStarMechanic_GhostSpeed * dt);
	SlSimdMath::SlVector4 racer = RaceHandler::GetCar(0)->GetPhysPosition();
	FaceTarget(racer, 0.1f, false);
}

void AllStarMechanics_WaveObject::MoveGrunt(float dt)
{
	SlSimdMath::SlVector4 target = GetTargetAhead(100.0f, 20.0f, 30.0f);
	MoveToTarget(target, g_AllStarMechanic_GruntSpeed * dt);
	SlSimdMath::SlVector4 racer = RaceHandler::GetCar(0)->GetPhysPosition();
	FaceTarget(racer, 0.1f, false);
}

void AllStarMechanics_WaveObject::WaitToAttack(float dt)
{
	const float timer = dt + m_timer;
	m_timer = timer;
	if (timer > 5.0f && m_behaviour != kBehaviour_Attack)
	{
		m_behaviour = kBehaviour_Attack;
	}
	CheckHitByWeapon();
}

void Race_GameTypeAllStarsMechanic::TriggerObjectUpdate(float dt)
{
	for (int i = 0; i < 100; ++i)
	{
		AllStarMechanics_WaveObject* const object = &m_waves[i];
		if (object->m_playState != AllStarMechanics_WaveObject::kWaveState_InPlay)
		{
			continue;
		}
		switch (object->m_behaviour)
		{
		case AllStarMechanics_WaveObject::kBehaviour_Start:
			object->m_behaviour = AllStarMechanics_WaveObject::kBehaviour_Wait;
			break;
		case AllStarMechanics_WaveObject::kBehaviour_Wait:
			object->WaitToAttack(dt);
			break;
		case AllStarMechanics_WaveObject::kBehaviour_Attack:
			if (object->m_type == AllStarsWaveType_Grunt)
			{
				object->FightGrunt(dt);
			}
			else if (object->m_type == AllStarsWaveType_Ghost)
			{
				object->FightGhost(dt);
			}
			break;
		case AllStarMechanics_WaveObject::kBehaviour_Leave:
			object->CheckHitByWeapon();
			object->SetBehaviour(AllStarMechanics_WaveObject::kBehaviour_Done);
			break;
		case AllStarMechanics_WaveObject::kBehaviour_Done:
			object->Deactivate(dt);
			break;
		}
		switch (object->m_type)
		{
		case AllStarsWaveType_Grunt:
			object->MoveGrunt(dt);
			break;
		case AllStarsWaveType_Bullet:
			object->MoveBullet(dt);
			break;
		case AllStarsWaveType_Ghost:
			object->MoveGhost(dt);
			break;
		}
		if ((object->m_hitFlags & 1) != 0)
		{
			object->m_hitFlags &= 0xFFFFFFFE;
			object->m_speed = object->m_speed / 1.5f;
		}
	}
}

// The all-stars mechanic mode's destructor: the mode stops (a word cleared, a word set to 1234), its counters
// and faults clear and its 100 wave objects (0x590 bytes each) go, last first.

Race_GameTypeAllStarsMechanic::~Race_GameTypeAllStarsMechanic()
{
	m_ready = 0;
	m_gameOverSent = 0;
	m_random.Seed(0x4D2);
	ClearCounters();
	m_faults.ASMMechanic::ResetAll();
	m_faults.m_current = 0;
	m_unknown236C4 = 0;
}

// ModeUpdate: the fault table drawn; once the mode is ready the Panza pickups are shown and the wave objects made.
// While racing: when the stage's breaks time runs out the next stage (of the difficulty's event) is taken; a fault
// is due every stage time / total breaks seconds (the clock starts again up to 2 s either side) and is given to
// the next racer in the order. Then the waves, the wave objects and the popup scores.
void Race_GameTypeAllStarsMechanic::ModeUpdate(float dt)
{
	DebugDrawScores();
	SetupTrackObjects();
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		UpdateControls();
		m_settings.m_breaksDuration -= dt;
		if (m_settings.m_breaksDuration < 0.0f)
		{
			++m_stageIndex;
			m_time = 0.0f;
			m_settings = m_events[GetClass()].m_stages[m_stageIndex];
			m_totalBreaks = m_settings.m_driftBreaks + m_settings.m_weaponBreaks + m_settings.m_visionBreaks + m_settings.m_steeringBreaks;
		}
		m_time += dt;
		if (m_events[GetClass()].m_stages[m_stageIndex].m_breaksDuration / static_cast<float>(m_totalBreaks) < m_time)
		{
			const int racer = m_faults.m_order.m_racers[static_cast<signed char>(GetProbableRacer())];
			DamageRacer(racer, GetProbableFault(m_totalBreaks));
			unsigned int value = RandGame.genrand_u32();
			m_time = static_cast<float>(static_cast<int>(value % 4000 - 2000)) / 1000.0f;
		}
		m_spawner.Update(dt);
		TriggerObjectUpdate(dt);
		UpdatePopupScores(dt);
	}
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
}

// The mode's pop-up scores: the same table and code as the Panza mode's.

void Race_GameTypeAllStarsMechanic::UpdatePopupScores(float deltaTime)
{
	for (unsigned int i = 0; i < kNumPopups; ++i)
	{
		float& timer = m_popups[i].m_time;
		if (timer > 0.0f)
		{
			timer -= deltaTime;
		}
	}
}

void Race_GameTypeAllStarsMechanic::AddPopupScore(SlSimdMath::SlVector4& position, unsigned int score)
{
	PopupScore* const popups = m_popups;
	for (unsigned int i = 0; i < kNumPopups; ++i)
	{
		PopupScore& popup = popups[i];
		if (popup.m_time <= 0.0f)
		{
			popup.m_score = score;
			popup.m_time = 2.0f;
			popup.m_position = SlSimdMath::SlVector4(position);
		}
	}
}
