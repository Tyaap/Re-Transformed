#include "Libraries/Race/Source/RacingGame/Race_GameTypePanzaEnemy.h"
#include "Libraries/Race/Source/RaceEventHashes.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Race_GameTypePanza.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/Race_GameTypePanzaSpawner.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include <string.h>
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Race_GameTypeTargetSmash.h"

#include "Race_GameTypeItemCollect.h"
#include "TargetSmash_Target.h"
#include "ResourceList.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeClockManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "GameConfig.h"
#include "GameDatabase.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

static int BoostBonus = 3;                                           // 0x00B8BA20  "BoostBonus"
float g_Panza_TimeLimit = 90.0f;                     // 0x00B8BA24

namespace
{
	const unsigned int kNumObjects = 100;
	const unsigned int kNumSpawners = 0x80;
	const unsigned int kNumEnemyTypes = 12;

	// the race mode events
	// Guessed: the names.
	enum
	{
		kModeEvent_ObjectShot = 8,
		kModeEvent_RacerHit = 0x200
	};

	const unsigned int kHash_DefaultTargetsFolder = 0x63867D3C;
}

// The track's folder of the variation: its triggers become the spawners; the folder, its pickups and
// the mode's weapons go on and the track's default targets (only known by the hash) off.

Panza_WaveObject::~Panza_WaveObject()
{
}

Race_GameTypePanza::~Race_GameTypePanza()
{
	m_setUp = 0;
	m_gameOverSent = 0;
	m_random.Seed(0x4D2);
	ResetPanzas();
}

void Race_GameTypePanza::SerialiseModeXmlData(SlXMLAttribute* attribute, unsigned int mode)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "Panza";
	}
	if (mode != 0)
	{
		SlXMLAttribute* const section = SlXML::AccessAttribute(attribute, sheet, mode, 1);
		if (section != 0)
		{
			SlXML::AccessS32(section, "BoostBonus", &BoostBonus, mode, 1, 1000);
		}
	}
}

// The mode's start: the flag cleared, no spawners in use and the words set to 0 and 2; each of the 0x80 spawners is told its mode,
// each of the 100 panzas knows the mode, the 12 popup scores (0x108 bytes each) are off; then the mode resets.

void Race_GameTypePanza::Init()
{
	m_enemiesMade = 0;
	m_startHealth = 0;
	m_knownEnemyTypes = 2;
	m_spawnerCount = 0;
	for (unsigned int i = 0; i < kNumSpawners; ++i)
	{
		m_spawners[i].Init(this);
	}
	for (unsigned int i = 0; i < kNumObjects; ++i)
	{
		m_objects[i].m_pMode = this;
	}
	for (unsigned int i = 0; i < kNumEnemyTypes; ++i)
	{
		m_enemyTypes[i].m_used = 0;
	}
	Reset();
}
// EnableGameNodes: the base switches the mode's nodes; when they were switched on the mode
// notes that it has to set itself up.
int Race_GameTypePanza::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_setUp = 1;
	}
	return 1;
}

// Every player starts again: no score, no combo, the mode's starting health.
void Race_GameTypePanza::ResetPanzas()
{
	for (int i = 0; i < 8; ++i)
	{
		m_players[i].m_score = 0;
		m_players[i].m_combo = 0;
		m_players[i].m_comboCount = 0;
		m_players[i].m_lastScoreTime = 0.0f;
		m_players[i].m_bonusScore = 0;
		m_players[i].m_health = m_startHealth;
	}
}

// 0x007A2F70 folded into Race_GameTypeTargetSmash::UpdateCurrentPositions on PC (identical code)
void Race_GameTypePanza::UpdateCurrentPositions(RacePosition* positions)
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

void Race_GameTypePanza::UpdateGameOverCheck()
{
	// over when no human player has health left, or when the time is up
	bool allDead = true;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			const Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0 && racer->m_pRacerStats != 0 && racer->m_control != EControlType_AI &&
				racer->m_control != EControlType_RemoteAI && m_players[i].m_health > 0)
			{
				allDead = false;
			}
		}
	}
	const float timeLeft = g_Panza_TimeLimit - RaceHandler::m_RaceTime.m_fTime;
	if (timeLeft <= 0.0f || allDead)
	{
		SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
	}
}

// the first pooled object of the given kind that is waiting (state 1), or -1
unsigned int Race_GameTypePanza::FindInactiveObject(unsigned int kind)
{
	for (unsigned int i = 0; i < kNumObjects; ++i)
	{
		if (m_objects[i].m_playState == Panza_WaveObject::kWaveState_Inactive && static_cast<unsigned int>(m_objects[i].m_slot) == kind)
		{
			return i;
		}
	}
	return 0xFFFFFFFF;
}

// the first of the pool not in use, -1 when all are
int Race_GameTypePanza::FindFreeObject()
{
	for (unsigned int i = 0; i < 100; ++i)
	{
		if (m_objects[i].m_playState == Panza_WaveObject::kWaveState_Unused)
		{
			return i;
		}
	}
	return -1;
}

unsigned int Race_GameTypePanza::AddPhantomForType(Panza_WaveObject* objects, int index, const char* name)
{
	const unsigned int definition = _stricmp(name, "Panza_EggRobo") == 0
		? SlStringIdHash<22>::Calc("panza_eggrobo_phantom", kFnvOffsetBasis)
		: SlStringIdHash<20>::Calc("PanzaTriggerPhantom", kFnvOffsetBasis);
	objects[index].SetupPhantom(index, definition, HASH_Checkpoint, 0, 0);
	return definition;
}

void Race_GameTypePanza::AddPopupScore(SlSimdMath::SlVector4& position, unsigned int score)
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

bool Race_GameTypePanza::ActivateSpawner(const char* tag)
{
	const unsigned int hash = Hash(tag);
	bool found = false;
	for (int i = 0; i < static_cast<int>(kNumSpawners); ++i)
	{
		Panza_WaveSpawner& spawner = m_spawners[i];
		if (spawner.m_tagHash == hash)
		{
			spawner.Reset();
			spawner.Activate();
			found = true;
		}
	}
	return found;
}

void Race_GameTypePanza::Reset()
{
	m_setUp = 0;
	m_gameOverSent = 0;
	m_random.Seed(1234);
	ResetPanzas();
}

// A score for a player: scores within two seconds of each other build a combo that multiplies it.
int Race_GameTypePanza::CalculateBonusScore(unsigned int player, unsigned int score)
{
	const float now = RaceHandler::m_RaceTime.m_fTime;
	float& lastScoreTime = m_players[player].m_lastScoreTime;
	const float elapsed = now - lastScoreTime;
	if (elapsed < 2.0f)
	{
		lastScoreTime = now;
		++m_players[player].m_combo;
		return (m_players[player].m_combo + 1) * score;
	}
	lastScoreTime = now;
	m_players[player].m_combo = 0;
	return (m_players[player].m_combo + 1) * score;
}

void* Race_GameTypePanza::RacerHitCollision(int racer, int object)
{
	Racer* const car = RaceHandler::m_ppCar != 0 && racer >= 0 && racer < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[racer] : 0;
	SlowdownSeverity severity;
	severity.m_value = SlowdownSeverity::kSeverity_Medium;
	WeaponObject::ApplyFullWeaponEffect(car, ::status_SpinOut, severity);
	m_objects[object].SetBehaviour(Panza_WaveObject::kState_Die);
	int& health = m_players[racer].m_health;
	health -= m_objects[object].m_damage;
	return &health;
}

// the player's mode score and the time of the last one, then the racer's own stats
void Race_GameTypePanza::PlayerAddScore(unsigned int player, int score)
{
	if (m_gameOverSent == 0)
	{
		m_players[player].m_score += score;
		m_players[player].m_lastScoreTime = RaceHandler::m_RaceTime.m_fTime;
		if (RaceHandler::m_ppCar != 0 && static_cast<int>(player) >= 0 && static_cast<int>(player) < RaceHandler::m_iNumCarsInRace
			&& RaceHandler::m_ppCar[player] != 0)
		{
			RaceHandler::m_ppCar[player]->m_pRacerStats->m_score += score;
		}
	}
}

void Race_GameTypePanza::RaceEventInterface(int racer, int event, int data, void* node)
{
	if (RaceHandler::m_ppCar == 0 || racer < 0 || racer >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[racer] == 0)
	{
		return;
	}
	if (event == static_cast<int>(HASH_TargetSmash))
	{
		if (node != 0)
		{
			const char* tag = static_cast<SeNodeBase*>(node)->m_pTag;
			if (tag == 0)
			{
				tag = "NoTag";
			}
			ActivateSpawner(tag);
		}
	}
	else if (event == ::kRaceEvent_BarrierShot)
	{
		SendNetMessage_RaceModeEvent(racer, kModeEvent_ObjectShot, data, 0);
	}
	else if (event == HASH_Checkpoint)
	{
		SendNetMessage_RaceModeEvent(racer, kModeEvent_RacerHit, data, 0);
	}
}

void Race_GameTypePanza::OnNetMessage_RaceModeEvent(int racer, int event, int data, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		m_gameOverSent = 1;
		break;
	case kModeEvent_ObjectShot:
	{
		m_objects[data].SetBehaviour(Panza_WaveObject::kState_Hit);
		const int value = m_objects[data].m_scoreValue;
		if (0 < value)
		{
			PlayerAddScore(static_cast<unsigned int>(racer), CalculateBonusScore(static_cast<unsigned int>(racer), static_cast<unsigned int>(value)));
		}
		break;
	}
	case kModeEvent_RacerHit:
		RacerHitCollision(racer, data);
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, data, extra);
}

// The definition of an enemy from its model, 0 for another name. The reference found is released:
// the entity manager keeps the definition alive.
SeDefinitionNode* Race_GameTypePanza::FindEnemyDefinition(const char* name)
{
	const char* path = 0;
	if (_stricmp(name, "Panza_Grunt") == 0)
	{
		path = "assets/default/gamemodes/scenes/genericghost_entity.mb:se_entity_root_genericghost.model";
	}
	if (_stricmp(name, "Panza_Bullet") == 0)
	{
		path = "assets/default/gamemodes/scenes/heart_entity.mb:se_entity_root_heart.model";
	}
	if (_stricmp(name, "Panza_Ghost") == 0)
	{
		path = "assets/default/gamemodes/scenes/genericghost_entity.mb:se_entity_root_genericghost.model";
	}
	if (_stricmp(name, "Panza_EggRobo") == 0)
	{
		path = "assets/default/levels/skysanctuary/scenes/flighteggrobo_entity.mb:se_entity_root_flighteggrobo.model";
	}
	else if (path == 0)
	{
		return 0;
	}
	return SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(path).Get();
}

void Race_GameTypePanza::SetupTrackTargetsByFolder(char* folderName)
{
	const SePtr<SeInstanceNode> triggers = FindTrackFolder(folderName, "SpawnTriggers/");
	CreateSpawnersFromFolder(SePtr<SeGraphNode>(triggers.Get()));
	const SePtr<SeInstanceNode> folder = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(FnvHashString(folderName));
	if (folder.Get() != 0)
	{
		folder.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	const SePtr<SeInstanceNode> pickups = FindTrackFolder(folderName, "Panza_Pickups/");
	if (pickups.Get() != 0)
	{
		pickups.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	const SePtr<SeInstanceNode> weapons = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(SlStringIdHash<13>::Calc("PanzaWeapons", kFnvOffsetBasis));
	if (weapons.Get() != 0)
	{
		weapons.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	SePtr<SeInstanceNode> defaults;
	defaults = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(kHash_DefaultTargetsFolder);
	if (defaults.Get() != 0)
	{
		defaults.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

// Up to 26 objects of a kind this level uses made from the named enemy, waiting and hidden, at
// the origin, with the trigger phantom of their type.
void Race_GameTypePanza::InitEnemyPool(char* name, int kind)
{
	if ((m_knownEnemyTypes & (1u << (kind & 0x1F))) == 0)
	{
		return;
	}
	SeDefinitionNode* const definition = FindEnemyDefinition(name);
	if (definition == 0)
	{
		SlDebugPrintfNoLevel("InitEnemyPool Failed : %s\n", name);
		return;
	}
	for (int count = 0x1A; count != 0; --count)
	{
		const int index = FindFreeObject();
		if (index < 0)
		{
			continue;
		}
		GameTypeRace_Trigger& trigger = m_objects[index];
		{
			const SePtr<SeInstanceNode> instance = definition->Instance(0, static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get()), 1);
			trigger.m_node = instance;
		}
		if (trigger.m_node.Get() == 0)
		{
			continue;
		}
		AddPhantomForType(m_objects, index, name);
		SlSimdMath::SlMat::Identity().Store(trigger.m_matrix);
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(trigger.m_node.Get());
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlSimdMath::SlMat::Identity().Store(node->m_local);
		SeNodeBase* const base = trigger.m_node.Get();
		base->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		trigger.m_playState |= Panza_WaveObject::kWaveState_Inactive;
		trigger.m_poolDelay = 0;
		trigger.m_unknown373 = 1;
		m_objects[index].m_slot = kind;
	}
}

Panza_WaveSpawner::~Panza_WaveSpawner()
{
}

Race_GameTypePanza::Race_GameTypePanza()
{
	Init();
}

void Race_GameTypePanza::ModeUpdate(float time)
{
	if (m_setUp != 0 && m_enemiesMade == 0)
	{
		SetupTrackTargetsByFolder(const_cast<char*>("Panza1"));
		InitEnemyPool(const_cast<char*>("Panza_Grunt"), 0);
		InitEnemyPool(const_cast<char*>("Panza_Bullet"), 1);
		InitEnemyPool(const_cast<char*>("Panza_EggRobo"), 0xB);
		m_enemiesMade = 1;
	}
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		for (unsigned int i = 0; i < m_spawnerCount; ++i)
		{
			m_spawners[i].Update(time);
		}
		for (unsigned int i = 0; i < kNumObjects; ++i)
		{
			Panza_WaveObject& object = m_objects[i];
			if (object.m_playState == Panza_WaveObject::kWaveState_InPlay)
			{
				// the panza's own update
				object.Update(time);
			}
		}
		UpdatePopupScores(time);
	}
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
}

void Race_GameTypePanza::UpdatePopupScores(float deltaTime)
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
