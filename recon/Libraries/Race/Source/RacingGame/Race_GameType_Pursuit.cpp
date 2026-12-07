#include "Libraries/Race/Source/WTEventInfo.h"
#include "Libraries/Race/Source/RaceEventHashes.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Pursuit.h"
#include "CameraBase.inl"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Libraries/Race/Source/Race_GameTypeBarriers.h"

#include "CameraManager.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "GameCamera.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "PursuitCamera.h"
#include "PursuitEndCamera.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_PursuitVehicle.h"
#include "PursuitWeaponUI.h"
#include "RaceHandler.h"

#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/ScoringMoveSetup.h"
#include "SeRender/Common/SeCamera.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/User.h"
#include "WeaponObject.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "cFrontEndManager.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "HudMsgParam.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SmsMsgParam.h"
#include <math.h>
#include <new>
#include <stdio.h>
#include <string.h>
#include "GameStringHashes.h"
#include "SlowdownSeverity.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "PursuitClassTuning.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "RacerNavMarker.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "WeaponLaunchProperties.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Race_GameTypeBase.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/RacerAudio.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

#include "Libraries/Race/Source/GameDatabase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "Track.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/HUDObject_GMVersusScore.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_PursuitBarriers.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class RacePosition;
class SlXMLAttribute;

unsigned int gPursuitDisableAttacks;                                // 0x00C4AEB8
unsigned int g_Race_GameTypePursuit_weaponSlowdownLevel[3];                  // 0x00C4AEBC  Slowdown_Mine, _Barrier, _Impulse

extern const char* g_Pursuit_SoundBank = "TankPursuit.bnk";                 // 0x00B896A8  "TankPursuit.bnk"
int g_Pursuit_MineWeaponType = 48;                                    // 0x00B896AC
int g_Race_GameTypePursuit_BarrierWeaponType = 50;                    // 0x00B896B0  (0x32)
int g_Race_GameTypePursuit_ImpulseWeaponType = 51;                    // 0x00B896B4

namespace
{
	const unsigned int kNumFormationColumns = 5;
	const unsigned int kNumFormationPatterns = 4;
	const unsigned int kNumFormationSlots = 6;
	const unsigned int kMaxLevels = 8;
	const unsigned int kMaxRounds = 32;

	const unsigned int kNumLineNodes = 0x20;
	const unsigned int kNumRounds = 3;

	const unsigned int kAllHudElements = 0xFFFFFFFF;
	const int kCamera_Pursuit = 0xC;

	// the race mode events
	enum ePursuitEvent
	{
		kEvent_Ignored = 2,
		kEvent_BarrierHit = 4,
		kEvent_BarrierShot = 0x10,
		kEvent_WeaponShot = 0x20,
		kEvent_WeaponHit = 0x200
	};

	const unsigned int kNumSetupRounds = 10;
	const unsigned int kNumRacerSlots = 0x10;
	const float kGraceTime = 10.0f;
	float kDerezDistance = 500.0f;                 // 0x00B896B8  (writable data in the original)
	float kDerezTime = 3.0f;                       // 0x00B896BC  (writable data in the original)

	const int kEvent_HitByWeapon = -0x3E85CFEC;
}

int g_Race_GameTypePursuit_playerHealth = 100;                        // 0x00B896C0  Player_Health
int g_Race_GameTypePursuit_pickupHealth = 1;                          // 0x00B896C4  Pickup_Health
int sDamage_Mine = 1;                                         // 0x00B896C8  Damage_Mine
int sDamage_Barrier = 1;                         // 0x00B896CC  Damage_Barrier
int sDamage_Impulse = 1;                         // 0x00B896D0  Damage_Impulse
float g_Race_GameTypePursuit_classMinSpeed = 20.0f;                   // 0x00B896D4  Class_Min_Speed
float g_Race_GameTypePursuit_classMaxSpeed = 85.0f;                   // 0x00B896E4  Class_Max_Speed
float PursuitVehicle::maxAcceleration = 10.0f;                        // 0x00B896F4
extern const char* g_Pursuit_VariantTuningFile = "GameData\\WiiUPursuit_Tuning.dat"; // 0x00B896F8  "GameData\\WiiUPursuit_Tuning.dat"
extern const char* g_Pursuit_TuningFile = "GameData\\Pursuit_Tuning.dat";   // 0x00B896FC  "GameData\\Pursuit_Tuning.dat"

// The tuning colours (Pursuit XML "Colour_Hit", "Colour_Level0".."Colour_Level9" by the badnik's
// health level, "Colour_Mine", "Colour_Barrier", "Colour_Impulse").
SlSimdMath::SlVector4 g_Pursuit_HitColour(10.0f, 0.0f, 0.0f, 1.0f);    // 0x00B89720
SlSimdMath::SlVector4 g_Pursuit_LevelColours[10] = {    // 0x00B89730
	SlSimdMath::SlVector4(3.0f, 0.2f, 0.0f, 1.0f),
	SlSimdMath::SlVector4(3.0f, 2.0f, 0.0f, 1.0f),
	SlSimdMath::SlVector4(0.5f, 5.0f, 10.0f, 1.0f),
	SlSimdMath::SlVector4(0.0f, 3.0f, 3.0f, 1.0f),
	SlSimdMath::SlVector4(0.0f, 0.05f, 10.0f, 1.0f),
	SlSimdMath::SlVector4(0.25f, 0.0f, 5.0f, 1.0f),
	SlSimdMath::SlVector4(10.0f, 10.0f, 10.0f, 1.0f),
	SlSimdMath::SlVector4(0.0f, 0.0f, 0.0f, 1.0f),
	SlSimdMath::SlVector4(0.0f, 0.0f, 0.0f, 1.0f),
	SlSimdMath::SlVector4(0.0f, 0.0f, 0.0f, 1.0f)
};
SlSimdMath::SlVector4 g_Pursuit_MineColour(0.5f, 15.0f, 0.0f, 1.0f);    // 0x00B897D0
SlSimdMath::SlVector4 g_Pursuit_BarrierColour(15.0f, 0.5f, 50.0f, 1.0f);    // 0x00B897E0
SlSimdMath::SlVector4 g_Pursuit_ImpulseColour(15.0f, 0.5f, 0.0f, 1.0f);    // 0x00B897F0
float g_Race_GameTypePursuit_pickupBurstHeight = 0.3f;   // 0x00B89800

// The pursuit itself. Members: the game is over, the pursuit vehicle (Bad Nik's tank; its racing line, its position and
// heading), the end camera's elevation setting, Bad Nik's health, the racers cannot be hurt by the tank, the tank has
// reached its start, the game nodes are on, the entities are set up, a grace timer, the end delay, each racer's health,
// a 0x1C-byte record per racer (time out of range of the tank, eliminated, hits taken, weapons shot, shots at the tank,
// a timer), a flag for the game played with the tablet GamePad (never on the PC), the time limit and the time left,
// 32 used time pickups with the time each stays away and a flag for the pursuit having succeeded.
// Not verified against the running game. The functions are named from the matched symbol list (same names and callees).
// Racer::IsDRCPlayer returns 0 on PC, so Completed's pad player branch never runs. The k*
// names are descriptive.

int g_Race_GameTypePursuit_endCamera;                                        // 0x00C4AECC  endCamera

PursuitClassTuning g_Race_GameTypePursuit_ClassTables[4][3];  // 0x00C4A648

// WeaponNetMessage replays a remote pursuit attack by its weapon type (the tuning words): a mine at the launch position
// moved along the launch direction by the network time (1/256 units; w cleared), with an unrotated matrix at the launch
// position; a barrier; or an impulse at the launch position with that time.

unsigned int g_WeaponOnAnimHash = FnvHashString("assets/default/gamemodes/scenes/bossnikwithguns_entity.mb:se_entity_root_bossnikwithguns|se_animator_bossnikwithguns|se_anim_stream_bossnikwithguns|weapon_on.anim");                                     // 0x00C4AF14
unsigned int g_WeaponIdleAnimHash = FnvHashString("assets/default/gamemodes/scenes/bossnikwithguns_entity.mb:se_entity_root_bossnikwithguns|se_animator_bossnikwithguns|se_anim_stream_bossnikwithguns|weapon_idle.anim");                                   // 0x00C4AF18
unsigned int g_WeaponIdle02AnimHash = FnvHashString("assets/default/gamemodes/scenes/bossnikwithguns_entity.mb:se_entity_root_bossnikwithguns|se_animator_bossnikwithguns|se_anim_stream_bossnikwithguns|weapon_idle02.anim");                                 // 0x00C4AF1C
unsigned int g_WeaponiconOffAnimHash = FnvHashString("assets/default/gamemodes/scenes/bossnikwithguns_entity.mb:se_entity_root_bossnikwithguns|se_animator_bossnikwithguns|se_anim_stream_bossnikwithguns|weaponicon_off.anim");                                // 0x00C4AF20
unsigned int g_DieAnimHash = FnvHashString("assets/default/gamemodes/scenes/bossnikwithguns_entity.mb:se_entity_root_bossnikwithguns|se_animator_bossnikwithguns|se_anim_stream_bossnikwithguns|die.anim");                                          // 0x00C4AF24

void Race_GameTypePursuit::SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent != 0)
	{
		SlXML::AccessF32(parent, "maxAcceleration", &PursuitVehicle::maxAcceleration, flags, 0.01f, 1000.0f, 0.01f);
		SlXML::AccessBool(parent, "DisableAttacks", &gPursuitDisableAttacks, flags);
		SlXML::AccessU32(parent, "Slowdown_Mine", &g_Race_GameTypePursuit_weaponSlowdownLevel[0], flags, 0, 2);
		SlXML::AccessU32(parent, "Slowdown_Barrier", &g_Race_GameTypePursuit_weaponSlowdownLevel[1], flags, 0, 2);
		SlXML::AccessU32(parent, "Slowdown_Impulse", &g_Race_GameTypePursuit_weaponSlowdownLevel[2], flags, 0, 2);
		SlXML::AccessVector(parent, "Colour_Hit", &g_Pursuit_HitColour, flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level0", &g_Pursuit_LevelColours[0], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level1", &g_Pursuit_LevelColours[1], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level2", &g_Pursuit_LevelColours[2], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level3", &g_Pursuit_LevelColours[3], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level4", &g_Pursuit_LevelColours[4], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level5", &g_Pursuit_LevelColours[5], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level6", &g_Pursuit_LevelColours[6], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level7", &g_Pursuit_LevelColours[7], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level8", &g_Pursuit_LevelColours[8], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Level9", &g_Pursuit_LevelColours[9], flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Mine", &g_Pursuit_MineColour, flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Barrier", &g_Pursuit_BarrierColour, flags, 0.0f, 50.0f, 0.01f);
		SlXML::AccessVector(parent, "Colour_Impulse", &g_Pursuit_ImpulseColour, flags, 0.0f, 50.0f, 0.01f);
	}
}

void Race_GameTypePursuit::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "Pursuit";
	}
	if (flags != 0)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, sheet, flags, 1);
		SerialiseModeXmlSheet(group, flags);
	}
}

int Race_GameTypePursuit::GetWeaponSlowdownLevel(RoundInfo::pursuitAttacks attack)
{
	return static_cast<int>(g_Race_GameTypePursuit_weaponSlowdownLevel[attack]);
}

void Race_GameTypePursuit::SetupGameModeUI(unsigned int)
{
	if (m_vehicle.m_dRCMode == 0)
	{
		return;
	}
	if (m_pWeaponUI == 0)
	{
		m_pWeaponUI = new PursuitWeaponUI();
		m_vehicle.SetUI(m_pWeaponUI);
	}
	(m_pWeaponUI)->Reset();
}

void Race_GameTypePursuit::DestroyGameModeUI()
{
	if (m_pWeaponUI == 0)
	{
		return;
	}
	m_vehicle.SetUI(0);
	delete*& m_pWeaponUI;
	m_pWeaponUI = 0;
}

// adds Bad Nick's icon after the racers' ones
unsigned int Race_GameTypePursuit::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int view)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maxItems, view);
	static const unsigned int hash = Hash("HUD_Map_Golden_Axe_Leg_Blue.tga");
	if (items != 0 && count < maxItems)
	{
		HUD::Minimap_Item* const item = &items[count];
		item->m_shown = 1;
		item->m_position = m_vehicle.m_position;
		item->m_icon = hash;
		++count;
	}
	return count;
}

// the impulse and mine formations: per column (0..4) and pattern (1..4) six slot bytes
void Race_GameTypePursuit::ReadWeaponFormations(Worksheet* worksheet)
{
	if (worksheet == 0)
	{
		return;
	}
	char name[128];
	for (unsigned int c = 0; c < kNumFormationColumns; ++c)
	{
		Column* const column = worksheet->GetColumnByIndex(c);
		if (column == 0)
		{
			continue;
		}
		unsigned char* slot = &m_impulseFormations[0][0][c];
		for (unsigned int pattern = 0; pattern < kNumFormationPatterns; ++pattern)
		{
			for (unsigned int i = 0; i < kNumFormationSlots; ++i)
			{
				sprintf_s(name, sizeof(name), "Impulse_%d_%d", pattern + 1, i);
				*slot = static_cast<unsigned char>(column->GetInt(name, 0));
				slot += kNumFormationColumns;
			}
		}
	}
	for (unsigned int c = 0; c < kNumFormationColumns; ++c)
	{
		Column* const column = worksheet->GetColumnByIndex(c);
		if (column == 0)
		{
			continue;
		}
		unsigned char* slot = &m_mineFormations[0][0][c];
		for (unsigned int pattern = 0; pattern < kNumFormationPatterns; ++pattern)
		{
			for (unsigned int i = 0; i < kNumFormationSlots; ++i)
			{
				sprintf_s(name, sizeof(name), "Mine_%d_%d", pattern + 1, i);
				*slot = static_cast<unsigned char>(column->GetInt(name, 0));
				slot += kNumFormationColumns;
			}
		}
	}
}

// per health level (up to eight) the attack rounds: column 0 gives their number (up to 32),
// column r the attack, weak spot, formation and weak spot time of round r
void Race_GameTypePursuit::ReadWeaponWaves(Worksheet* worksheet)
{
	unsigned int levels = m_vehicle.m_numLevels;
	if (levels > kMaxLevels)
	{
		levels = kMaxLevels;
	}
	if (worksheet == 0 || levels == 0)
	{
		return;
	}
	char attackName[128];
	char weakspotName[128];
	char formationName[128];
	char weakspotTimeName[128];
	char roundsName[128];
	for (unsigned int index = 0; index < levels; ++index)
	{
		const unsigned int level = index + 1;
		Column* column = worksheet->GetColumnByIndex(0);
		sprintf_s(roundsName, sizeof(roundsName), "level%d_rounds", level);
		unsigned int rounds = column->GetInt(roundsName, 0);
		if (rounds > kMaxRounds)
		{
			rounds = kMaxRounds;
		}
		if (column != 0)
		{
			sprintf_s(attackName, sizeof(attackName), "level%d_attack", level);
			sprintf_s(weakspotName, sizeof(weakspotName), "level%d_weakspot", level);
			sprintf_s(formationName, sizeof(formationName), "level%d_formation", level);
			sprintf_s(weakspotTimeName, sizeof(weakspotTimeName), "level%d_weakspot_time", level);
			for (unsigned int round = 0; round < rounds; ++round)
			{
				float weakspotTime = 0.0f;
				unsigned int attack = 0;
				unsigned int weakspot = 0;
				unsigned int formation = 0;
				column = worksheet->GetColumnByIndex(round);
				if (column != 0)
				{
					attack = column->GetInt(attackName, 0);
					weakspot = column->GetInt(weakspotName, 0);
					formation = column->GetInt(formationName, 0);
					weakspotTime = column->GetFloat(weakspotTimeName, 0.0f);
				}
				m_vehicle.SetRoundFormation(rounds, index, round, attack, weakspot, formation, weakspotTime);
			}
		}
	}
}

int Race_GameTypePursuit::EnableGameNodes(unsigned int enable)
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

// a short flash on the racer the tank hit
void Race_GameTypePursuit::TriggerLocalHitEffect(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	GameEffect* const effect = static_cast<GameEffect*>(
		RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_Homing_Impact_01));
	SeInstanceTransformNode* const node = racer->GetAttachNode(::eVehicleType_Current);
	if (effect != 0 && node != 0)
	{
		effect->Reparent(node);
		effect->Restart();
		effect->Start(0.0f);
		effect->SetDuration(2.0f);
	}
}

// once every racer is out and the game is over, the ones not yet eliminated are, and the
// completion is announced
void Race_GameTypePursuit::UpdateGameOverCheck()
{
	if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
	{
		return;
	}
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	if (numRacers != 0)
	{
		unsigned int eliminated = 0;
		for (unsigned int i = 0; i < numRacers; ++i)
		{
			if ((&m_racerRecords[i])->m_eliminated != 0)
			{
				++eliminated;
			}
		}
		if (eliminated < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers))
		{
			return;
		}
	}
	if (static_cast<unsigned char>(m_gameOverSent) == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer != 0 && (racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0)
		{
			PlayerEliminated(i, ::eFinishReason_Eliminated);
		}
	}
	SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
}

// gives every racer its own game camera back and shows the HUD again
void Race_GameTypePursuit::ResetEndCamera()
{
	if (g_Race_GameTypePursuit_endCamera != 1)
	{
		return;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		const unsigned int viewport = racer->m_view;
		if (viewport == 0xFFFFFFFF)
		{
			continue;
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_LETTERBOX_SHOW, viewport, 0, 0);
		CameraBase* const camera = racer->m_pGameCamera;
		if (camera != 0)
		{
			CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
			racer->SetDefaultGameCamera(0.0f);
			cameras->SetDefaultGameCameraForViewport(static_cast<int>(viewport), camera);
			cameras->ResetViewportToDefaultCamera(static_cast<int>(viewport));
		}
	}
	RaceHandler::m_pWorld->m_pHUDManager->ShowHudElements(kAllHudElements);
	g_Race_GameTypePursuit_endCamera = 0;
}

// the tank is destroyed: every racer still in reacts
void Race_GameTypePursuit::RegisterKillTank()
{
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		if (!((&m_racerRecords[i])->m_eliminated != 0))
		{
			const GenHashTable_AnimationHashes reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish1st);
			RaceHandler::GetCar(static_cast<int>(i))->RequestRacerReaction(reaction, 0.0f, 1);
		}
	}
}

void Race_GameTypePursuit::OnPostIntegrate(float dt)
{
	PursuitVehicle& tank = m_vehicle;
	tank.SetObjectFromPhysics();
	tank.UpdateTurret(dt);
}

// -1 asks about the pursuit as a whole, otherwise whether the racer was not eliminated
unsigned int Race_GameTypePursuit::Succeeded(int racer)
{
	if (g_GameConfig.m_allEventsSucceed != 0)
	{
		return 1;
	}
	if (racer == -1)
	{
		return static_cast<unsigned int>(m_succeeded);
	}
	const Racer* const car = RaceHandler::GetCar(racer);
	if (car == 0)
	{
		return 0;
	}
	return (car->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0;
}

// a racer's weapon hit the tank (a kill when its health is gone)
void Race_GameTypePursuit::WeaponPursuitEntityCollision(unsigned int racer, unsigned int)
{
	m_vehicle.HitByWeapon(0);
	Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0)
	{
		return;
	}
	car->HandleScoringMessage(static_cast<int>(HASH_Score_PursuitHitbadnik), 0, 1);
	if (m_vehicle.m_health == 0)
	{
		car->HandleScoringMessage(HASH_Score_EndingPursuitTankbuster, 0, 1);
	}
}

// how far ahead of the racer the tank is (0 once it is behind)
float Race_GameTypePursuit::GetderezDistance(unsigned int racer)
{
	float distance = 0.0f;
	Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	NavRacingLineTracker* const tankTracker = &m_vehicle;
	if (tankTracker != 0 && m_vehicle.m_location.m_pLine != 0 && car != 0)
	{
		using namespace SlSimdMath;
		const SlVec offset = SlVec(m_vehicle.m_position) - SlVec(car->GetPhysPosition());
		distance = Sqrt(LengthSq3(offset)).X();
		if (Dot3(SlVec(m_vehicle.m_velocity), offset).X() < 0.0f)
		{
			distance = 0.0f;
		}
		// both track distances are read and discarded
		tankTracker->GetTrackDist();
		car->m_lineTracker.GetTrackDist();
	}
	return distance;
}

void Race_GameTypePursuit::ApplyRacerSlowdown(unsigned int racer, SlowdownSeverity severity)
{
	Racer* car = 0;
	if (RaceHandler::m_ppCar != 0 && static_cast<int>(racer) >= 0 && static_cast<int>(racer) < RaceHandler::m_iNumCarsInRace)
	{
		car = RaceHandler::m_ppCar[racer];
	}
	car->StartRacerSlowDown(severity, 0, SlowdownOriginator_None);
}

void Race_GameTypePursuit::WeaponNetMessage(WeaponLaunchProperties* launch)
{
	if (launch == 0)
	{
		return;
	}
	const int type = launch->m_type;
	if (type == g_Pursuit_MineWeaponType)
	{
		const SlSimdMath::SlVec start(launch->m_position);
		const SlSimdMath::SlVec direction(launch->m_direction);
		const float time = static_cast<int>(launch->m_flags) * (1.0f / 256.0f);
		SlSimdMath::SlVector4 position;
		SlSimdMath::ClearW(direction * time + start).Store(position);
		SlSimdMath::SlMatrix4 matrix;
		SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
		SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(matrix.row[1]);
		SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(matrix.row[2]);
		start.Store(matrix.row[3]);
		TriggerMine(0, matrix, position);
		return;
	}
	if (type == g_Race_GameTypePursuit_BarrierWeaponType)
	{
		TriggerBarrier(launch);
		return;
	}
	if (type == g_Race_GameTypePursuit_ImpulseWeaponType)
	{
		SlSimdMath::SlVector4 position = launch->m_position;
		TriggerImpulse(position, static_cast<int>(launch->m_flags) * (1.0f / 256.0f));
	}
}

// a racer is out; when it was the last one the game ends after a short delay
void Race_GameTypePursuit::EliminatePlayer(unsigned int racer)
{
	int& eliminated = (&m_racerRecords[racer])->m_eliminated;
	if (eliminated != 0)
	{
		return;
	}
	eliminated = 1;
	unsigned int stillIn = 0;
	for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i)
	{
		if (!((&m_racerRecords[i])->m_eliminated != 0))
		{
			++stillIn;
		}
	}
	if (stillIn != 0)
	{
		PlayerEliminated(racer, ::eFinishReason_Eliminated);
		return;
	}
	if (static_cast<unsigned char>(m_gameOverSent) == 0)
	{
		m_endDelay = 4.0f;
		m_gameOverSent = 1;
	}
}

// the difficulty (classes above 2 count as 0)
unsigned int Race_GameTypePursuit::GetClass()
{
	const int difficulty = g_GameConfig.m_aiDifficulty;
	return difficulty >= 0x3 ? 0 : static_cast<unsigned int>(difficulty);
}

void Race_GameTypePursuit::SetPursuitVariables()
{
	const PursuitClassTuning& first = g_Race_GameTypePursuit_ClassTables[GetClass()][0];
	const float timeLimit = first.m_time;
	m_timeLimit = timeLimit;
	m_timeLeft = timeLimit;
	m_timeLimit2 = first.m_startingLives;
	m_timeLimit3 = first.m_totalRounds;
	m_vehicle.m_health = first.m_badNickHealth;
	for (unsigned int round = 0; round < kNumRounds; ++round)
	{
		const PursuitClassTuning& source = g_Race_GameTypePursuit_ClassTables[GetClass()][round];
		PursuitRoundInfo& info = m_vehicle.m_rounds[round];
		info.m_targetDistance = source.m_vehicleTargetDistance;
		info.m_exposedTime = source.m_attackTimeMin;
		info.m_exposedTimeRange = source.m_attackTimeMax;
		info.m_skill = source.m_vehicleSkill;
		info.m_speedA = source.m_startingDistance;
		info.m_speedB = source.m_boostDistance;
		info.m_unknown18 = 0.0f;
		PursuitAttackDef* const attacks = m_vehicle.m_attackDefs[round];
		attacks[0].m_hits = source.m_weaponHitsMine;
		attacks[0].m_lead = source.m_startDelayMine;
		attacks[1].m_hits = source.m_weaponHitsBarrier;
		attacks[1].m_lead = source.m_startDelayBarrier;
		attacks[1].m_minGaps = source.m_minGapsInBarrier;
		attacks[1].m_maxGaps = source.m_maxGapsInBarrier;
		attacks[1].m_barrierOffset = source.m_randomBarrierGap;
		attacks[2].m_impulseSpeed = source.m_speedImpulse;
		attacks[2].m_hits = source.m_weaponHitsImpulse;
		attacks[2].m_lead = source.m_startDelayImpulse;
	}
}

// One column of the pursuit sheet: Bad Nik's health and damage, the chase vehicle, and the three weapon waves (mines,
// barriers, impulses), each with its fire rate, start delay and hit count; the formations and waves come from other
// columns of the same sheet. The same column is looked up three times, as the code does.
void Race_GameTypePursuit::PopulateSetup(ExcelData* data, const char* sheet, unsigned int index)
{
	if (data == 0)
	{
		return;
	}
	Worksheet* const worksheet = data->GetWorksheet(sheet);
	if (worksheet == 0)
	{
		return;
	}
	Column* column = worksheet->GetColumnByIndex(index);
	if (column != 0)
	{
		m_timeLimit = column->GetFloat("Time", 0.0f);
		g_Race_GameTypePursuit_classMinSpeed = column->GetFloat("Class_Min_Speed", 0.0f);
		g_Race_GameTypePursuit_classMaxSpeed = column->GetFloat("Class_Max_Speed", 0.0f);
		m_vehicle.m_unknown2348 = 0;
		const int health = column->GetInt("BadNick_Health", 0);
		m_vehicle.m_health = health;
		m_vehicle.m_maxHealth = health;
		m_vehicle.m_numLevels = column->GetInt("BadNick_HealthLevels", 0);
		m_vehicle.m_damagePerHit = column->GetInt("Damage_Default", 0);
		m_vehicle.m_damagePerHitExposed = column->GetInt("Damage_Weak", 0);
		m_vehicle.m_hitScrubSpeedTime = column->GetFloat("hitScrubSpeedTime", 0.0f);
		m_vehicle.m_hitScrubSpeedVal = column->GetFloat("hitScrubSpeedVal", 0.0f);
		g_Race_GameTypePursuit_playerHealth = column->GetInt("Player_Health", 0);
		g_Race_GameTypePursuit_pickupHealth = column->GetInt("Pickup_Health", 0);
	}
	column = worksheet->GetColumnByIndex(index);
	if (column != 0)
	{
		const float targetDistance = column->GetFloat("Vehicle_Target_Distance", 0.0f);
		const float attackTimeMin = column->GetFloat("Attack_Time_Min", 0.0f);
		m_vehicle.m_rounds[0].m_targetDistance = targetDistance;
		m_vehicle.m_rounds[0].m_exposedTime = attackTimeMin;
		m_vehicle.m_rounds[0].m_exposedTimeRange = attackTimeMin - attackTimeMin;
		m_vehicle.m_rounds[0].m_skill = 1.0f;
		const float startDistance = column->GetFloat("Starting_Distance", 0.0f);
		const float boostDistance = column->GetFloat("Boost_Distance", 0.0f);
		m_vehicle.m_rounds[0].m_speedA = startDistance;
		m_vehicle.m_rounds[0].m_speedB = boostDistance;
		m_vehicle.m_rounds[0].m_unknown18 = 0.0f;
	}
	column = worksheet->GetColumnByIndex(index);
	if (column != 0)
	{
		// mine wave
		const int mines = column->GetInt("Mines_in_Wave", 0);
		const float mineRate = column->GetFloat("Rate_of_Fire_Mine", 0.0f);
		const int mineHits = static_cast<int>(static_cast<unsigned int>(column->GetFloat("WeaponHits_Mine", 0.0f)));
		const float mineDelay = column->GetFloat("StartDelay_Mine", 0.0f);
		sDamage_Mine = column->GetInt("Damage_Mine", 0);
		m_vehicle.m_attackDefs[0][0].m_interval = mineRate;
		m_vehicle.m_attackDefs[0][0].m_mineTrackDistance = 1.0f;
		m_vehicle.m_attackDefs[0][0].m_lead = mineDelay;
		m_vehicle.m_attackDefs[0][0].m_kind = PursuitAttackDef::kKind_Mine;
		m_vehicle.m_attackDefs[0][0].m_numWaves = mines;
		m_vehicle.m_attackDefs[0][0].m_hits = mineHits;
		// barrier wave
		const int barriers = column->GetInt("Barriers_in_Wave", 0);
		const int minGaps = column->GetInt("Min_Gaps_in_Barrier", 0);
		const int maxGaps = column->GetInt("Max_Gaps_in_Barrer", 0);
		const float barrierRate = column->GetFloat("Time_Between_Waves_Barrier", 0.0f);
		const int randomGap = column->GetInt("Random_Barrier_Gap", 0);
		const int barrierHits = column->GetInt("WeaponHits_Barrier", 0);
		const float barrierDelay = column->GetFloat("StartDelay_Barrier", 0.0f);
		sDamage_Barrier = column->GetInt("Damage_Barrier", 0);
		m_vehicle.m_attackDefs[0][1].m_interval = barrierRate;
		m_vehicle.m_attackDefs[0][1].m_mineTrackDistance = 1.0f;
		m_vehicle.m_attackDefs[0][1].m_hits = barrierHits;
		m_vehicle.m_attackDefs[0][1].m_lead = barrierDelay;
		m_vehicle.m_attackDefs[0][1].m_kind = PursuitAttackDef::kKind_Barrier;
		m_vehicle.m_attackDefs[0][1].m_numWaves = barriers;
		m_vehicle.m_attackDefs[0][1].m_minGaps = minGaps;
		m_vehicle.m_attackDefs[0][1].m_maxGaps = maxGaps;
		m_vehicle.m_attackDefs[0][1].m_barrierOffset = randomGap;
		// impulse wave
		const int impulses = column->GetInt("Impulse_in_Wave", 0);
		const float impulseRate = column->GetFloat("Rate_of_Fire_Impulse", 0.0f);
		const float impulseSpeed = column->GetFloat("Speed_Impulse", 0.0f);
		const int impulseHits = static_cast<int>(static_cast<unsigned int>(column->GetFloat("WeaponHits_Impulse", 0.0f)));
		const float impulseDelay = column->GetFloat("StartDelay_Impulse", 0.0f);
		sDamage_Impulse = column->GetInt("Damage_Impulse", 0);
		m_vehicle.m_attackDefs[0][2].m_interval = impulseRate;
		m_vehicle.m_attackDefs[0][2].m_kind = PursuitAttackDef::kKind_Impulse;
		m_vehicle.m_attackDefs[0][2].m_impulseSpeed = impulseSpeed;
		m_vehicle.m_attackDefs[0][2].m_numWaves = impulses;
		m_vehicle.m_attackDefs[0][2].m_hits = impulseHits;
		m_vehicle.m_attackDefs[0][2].m_mineTrackDistance = 1.0f;
		m_vehicle.m_attackDefs[0][2].m_impulseAccuracy = 1.0f;
		m_vehicle.m_attackDefs[0][2].m_lead = impulseDelay;
	}
	ReadWeaponFormations(worksheet);
	ReadWeaponWaves(worksheet);
}

// everything back to the start (ResetEliminateRacer, ResetBarriers' callers and ResetPickups are
// inlined): the timers and counters, the tank, the racers' health and records, the pickups, the
// end camera, and each viewport's HUD (with the split screen layout when there are several)
void Race_GameTypePursuit::ResetState()
{
	m_unknown24DC = 0.0f;
	m_unknown24E0 = 0.0f;
	m_unknown24EC = 0;
	m_unknown24E4 = 0.0f;
	m_unknown24F4 = 0;
	m_unknown24E8 = 0.0f;
	m_unknown24F0 = 0.0f;
	const SlSimdMath::SlVec row0(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f));
	const SlSimdMath::SlVec row1(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f));
	const SlSimdMath::SlVec row2(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));
	const SlSimdMath::SlVec row3(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
	m_matrix.row[0] = row0;
	m_matrix.row[1] = row1;
	m_matrix.row[2] = row2;
	m_matrix.row[3] = row3;
	m_scoreTimer = -1.0f;
	m_graceTimer = kGraceTime;
	m_hudPending = 1;
	m_pendingScore = 0;
	m_unknown24FC = 0.0f;
	m_succeeded = 0;
	m_endDelay = 0.0f;
	m_unknown2508 = 0;
	m_vehicle.Reset();
	m_unknown2500 = 0.0f;
	m_gameOverSent = 0;
	m_unknown29A0 = 0;
	m_timeLeft = m_timeLimit;
	if (m_vehicle.m_dRCMode != 0)
	{
		for (unsigned int round = 0; round < kNumSetupRounds; ++round)
		{
			m_vehicle.m_attackDefs[round][0].m_mineTrackDistance = 1.0f;
			m_vehicle.m_attackDefs[round][2].m_mineTrackDistance = 1.0f;
		}
	}
	m_tankStarted = 0;
	for (unsigned int i = 0; i < kNumRacerSlots; ++i)
	{
		m_racerHealth[i] = g_Race_GameTypePursuit_playerHealth;
		PursuitRacerRecord* const record = (&m_racerRecords[i]);
		record->m_outOfRangeTime = 0.0f;
		record->m_timer = 0.0f;
		record->m_eliminated = 0;
		record->m_unknown14 = 0;
		record->m_tankShots = 0;
		record->m_hits = 0;
		record->m_shots = 0;
	}
	ResetBarriers();
	for (unsigned int i = 0; i < kNumLineNodes; ++i)
	{
		m_usedPickups[i].m_time = 0.0f;
		m_usedPickups[i].m_pNode = 0;
	}
	ResetEndCamera();
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_HIDE, racer->m_view, 0, 0);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_PLAYER_HEALTH_HIDE, racer->m_view, 0, 0);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BADNIK_HEALTH_HIDE, racer->m_view, 0, 0);
		if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse > 1 && RaceHandler::GetCar(i)->m_view != Racer::kNoView)
		{
			HUD::MsgParam layout(2);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DISABLE_ELEMENTS, RaceHandler::GetCar(i)->m_view,
				&layout, 1);
		}
	}
}

// CheckRacerElimination: a racer on the track (with its racing line tracker) farther than the derez
// distance behind the tank is out of range.
int Race_GameTypePursuit::CheckRacerElimination(unsigned int racer)
{
	Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car != 0)
	{
		const NavRacingLineTracker* const tracker = &car->m_lineTracker;
		if (tracker != 0 && GetderezDistance(racer) > kDerezDistance)
		{
			return 1;
		}
	}
	return 0;
}

// WaitEliminateRacer: an out of range racer not yet eliminated counts its time out of range and is
// eliminated after the derez time.
void Race_GameTypePursuit::WaitEliminateRacer(float dt, unsigned int racer)
{
	PursuitRacerRecord* const record = (&m_racerRecords[racer]);
	if (record->m_eliminated == 0)
	{
		record->m_outOfRangeTime += dt;
		if (kDerezTime <= record->m_outOfRangeTime)
		{
			EliminatePlayer(racer);
		}
	}
}

// ResetEliminateRacer: a racer back in range starts its time out of range again.
void Race_GameTypePursuit::ResetEliminateRacer(unsigned int racer)
{
	(&m_racerRecords[racer])->m_outOfRangeTime = 0.0f;
}

// the tablet GamePad pursuit: the class tables, mines at slowdown level 2 and every racer driven by a
// human (keeping its lives)
void Race_GameTypePursuit::StartGame()
{
	if (m_vehicle.m_dRCMode == 0)
	{
		return;
	}
	SetPursuitVariables();
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	g_Race_GameTypePursuit_weaponSlowdownLevel[0] = 2;
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer != 0)
		{
			racer->SwitchToHumanControl();
			racer->m_keepLives = 1;
		}
	}
}

void Race_GameTypePursuit::RegisterWeaponShot(unsigned int racer, unsigned int weapon, unsigned int attack)
{
	switch (attack)
	{
	case RoundInfo::pursuitAttack_Mine:
		MineCollisionWeapon(static_cast<int>(racer), static_cast<int>(weapon));
		++m_racerRecords[racer].m_shots;
		break;
	case RoundInfo::pursuitAttack_Barrier:
		BarrierCollisionWeapon(static_cast<int>(racer), static_cast<int>(weapon));
		++m_racerRecords[racer].m_shots;
		break;
	case RoundInfo::pursuitAttack_Impulse:
		ImpulseCollisionWeapon(static_cast<int>(racer), static_cast<int>(weapon));
		++m_racerRecords[racer].m_shots;
		break;
	case RoundInfo::pursuitAttack_Tank:
		WeaponPursuitEntityCollision(racer, weapon);
		++m_racerRecords[racer].m_tankShots;
		break;
	}
}

// the tank rammed the racer (unless the racers are protected)
void Race_GameTypePursuit::PursuitCollisionRacer(int racer, int)
{
	Racer* const car = RaceHandler::GetCar(racer);
	if (car == 0 || m_vehicle.m_deathState != 0)
	{
		return;
	}
	SlowdownSeverity severity;
	severity.m_value = SlowdownSeverity::kSeverity_Heavy;
	WeaponObject::ApplyFullWeaponEffect(car, ::status_Squash, severity, car->GetPhysPosition(),
		car->GetPhysPosition(), 0, 0);
	// ApplyRacerSlowdown with the barrier's level (inlined)
	SlowdownSeverity slowdown;
	slowdown.m_value = g_Race_GameTypePursuit_weaponSlowdownLevel[1];
	ApplyRacerSlowdown(static_cast<unsigned int>(racer), slowdown);
	m_racerHealth[static_cast<unsigned int>(racer)] -= sDamage_Barrier;
}

// the end of the pursuit: stickers for the local humans, each racer finishes (as a pass when the
// pursuit succeeded) and the first racer scores
void Race_GameTypePursuit::Completed(int)
{
	m_gameOverSent = 1;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			const int control = racer->m_control;
			::User* const user = racer->m_pUser;
			if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote && user != 0 &&
				racer->m_hitByWeapon == 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(user, "Power Edition!", 1, 0);
			}
		}
		SlDebugPrintfNoLevel("Adding Racer %u finisher. Completed().\n", i);
		const bool succeeded = m_succeeded != 0;
		int reason;
		if (m_vehicle.m_dRCMode != 0 && racer->IsDRCPlayer())
		{
			reason = succeeded ? 4 : 1;
		}
		else
		{
			reason = succeeded ? 1 : 4;
		}
		RaceHandler::AddFinisher(i, static_cast<::eFinishReason>(reason));
	}
	if (m_vehicle.m_dRCMode != 0 && m_vehicle.m_health != 0)
	{
		Racer* const first = RaceHandler::GetCar(0);
		if (first != 0)
		{
			first->HandleScoringMessage(static_cast<int>(HASH_Score_EndingWiiupursuitUntouched), 0, 1);
		}
	}
}

// every viewport watches the tank through the first racer still in's camera, the HUD hidden
void Race_GameTypePursuit::SetEndCamera()
{
	if (g_Race_GameTypePursuit_endCamera != 0)
	{
		return;
	}
	RaceHandler::m_pWorld->m_pHUDManager->HideHudElements(kAllHudElements);
	int watcher = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (!((&m_racerRecords[static_cast<unsigned int>(i)])->m_eliminated != 0))
		{
			watcher = i;
			break;
		}
	}
	GameCamera* const camera = RaceHandler::GetCar(watcher)->m_pGameCamera;
	camera->SwitchTo(kCamera_Pursuit);
	camera->Reset();
	PursuitEndCamera* const component = static_cast<PursuitEndCamera*>(camera->m_pCameras[camera->m_type]);
	component->m_pSubjectObject = m_vehicle.m_pPhantom;
	component->m_pTracker = &m_vehicle;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const unsigned int viewport = RaceHandler::GetCar(i)->m_view;
		if (viewport == 0xFFFFFFFF)
		{
			continue;
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_LETTERBOX_SHOW, viewport, 0, 0);
		CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
		cameras->SetDefaultGameCameraForViewport(static_cast<int>(viewport), static_cast<CameraBase*>(camera));
		cameras->ResetViewportToDefaultCamera(static_cast<int>(viewport));
	}
	g_Race_GameTypePursuit_endCamera = 1;
}

// UpdateHud: for every racer with a viewport, the first time after a reset the boss panel is set up (one player:
// messages 0x3B / 0x40 "BOSSNIK_HEALTH" / 0x3F, else 0x49 / 0x4C with the pursuit icon), then 0x45 and the face (0x48);
// one player shows 0x42; then Bad Nik's health fraction (health less one of its fields, over the health; message 0x3D or 0x4B)
// and the racer's health (over the player health tuning, at most 1, message 0x47). Afterwards the nav markers of local
// racers are switched off, and those with a viewport point at the tank with the pursuit icon.
// PursuitCamera::Update looks from one point to another with the up vector (the side and up axes normalised, the look
// direction with w cleared), writes that frame into its camera node (also to its edit-mode copy, marking the transform) and
// sets the node's field of view 45, near 1 and far 20000.
void Race_GameTypePursuit::UpdateHud(float)
{
	for (unsigned int i = 0; static_cast<int>(i) < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		if (m_hudPending != 0)
		{
			HUD::MsgParam icon;
			unsigned int id;
			if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse == 1)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SHOW, racer->m_view, 0, 0);
				icon.m_int = static_cast<int>(Hash("BOSSNIK_HEALTH"));
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SHOW_TEXT, racer->m_view, &icon, 1);
				id = 0x3F;
			}
			else
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BADNIK_HEALTH_SHOW, racer->m_view, 0, 0);
				icon.m_int = static_cast<int>(Hash("HUD_Pursuit_Icon_01a.tga"));
				id = 0x4C;
			}
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(static_cast<HUD::MsgID>(id), racer->m_view, &icon, 1);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_PLAYER_HEALTH_SHOW, racer->m_view, 0, 0);
			const HUD::MsgParam face(static_cast<int>(VersusGetFaceHash(i)));
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_PLAYER_HEALTH_SET_ICON, racer->m_view, &face, 1);
		}
		if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse == 1)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_CENTERED, racer->m_view, 0, 0);
		}
		const unsigned int health = m_vehicle.m_health;
		const HUD::MsgParam tank(static_cast<float>(health - m_vehicle.m_damage) / static_cast<float>(health));
		if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse == 1)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_SIZE, racer->m_view, &tank, 1);
		}
		else
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BADNIK_HEALTH_SET_SIZE, racer->m_view, &tank, 1);
		}
		float own = static_cast<float>(m_racerHealth[i]) / static_cast<float>(static_cast<unsigned int>(g_Race_GameTypePursuit_playerHealth));
		if (own > 1.0f)
		{
			own = 1.0f;
		}
		const HUD::MsgParam ownParam(own);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_PLAYER_HEALTH_SET_SIZE, racer->m_view, &ownParam, 1);
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote))
		{
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker != 0)
			{
				marker->Disable(0xFFFFFFFF);
			}
		}
	}
	SlSimdMath::SlVector4 tank;
	tank = m_vehicle.m_position;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote) && racer->m_view != Racer::kNoView)
		{
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker != 0)
			{
				marker->Enable(1, 0xFFFFFFFF, 1);
				marker->SetTargetPosn(tank, 0);
				marker->m_icons[0] = Hash("HUD_Pursuit_Icon_01a.tga");
			}
		}
	}
	m_hudPending = 0;
}

// the time left (the end once it runs out), the grace timer, and each racer: its own timer, its
// finish time kept at the race time while it has health, and out once the health is gone
void Race_GameTypePursuit::UpdateTime(float dt)
{
	if (m_timeLeft > 0.0f)
	{
		m_timeLeft -= dt;
		if (m_timeLeft <= 0.0f)
		{
			SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
		}
	}
	if (m_timeLeft < 0.0f)
	{
		m_timeLeft = 0.0f;
	}
	m_graceTimer -= dt;
	if (m_graceTimer < 0.0f)
	{
		m_graceTimer = 0.0f;
	}
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		const int& health = m_racerHealth[i];
		float& timer = m_racerRecords[i].m_timer;
		if (timer > 0.0f)
		{
			timer -= dt;
		}
		if (health > 0)
		{
			racer->m_pRacerStats->m_surviveTime = RaceHandler::m_RaceTime.m_fTime;
		}
		if (m_racerRecords[i].m_eliminated == 0 && health <= 0)
		{
			EliminatePlayer(i);
		}
	}
}

// A mine's or an impulse's trigger gets its phantom (an impulse's trigger is of index 2); the kind of the
// phantom is returned.

unsigned int Race_GameTypePursuit::AddPhantomForType(GameTypeRace_Trigger* triggers, unsigned int index, const char* name)
{
	unsigned int definition = 0;
	unsigned int message = 0;
	if (_stricmp(name, "Derez_Mine") == 0)
	{
		static const unsigned int phantom = FnvHashString("mine_phantom");
		message = HASH_Checkpoint;
		definition = phantom;
	}
	unsigned int triggerIndex = 0;
	if (_stricmp(name, "Derez_Impulse") == 0)
	{
		triggerIndex = 2;
		static const unsigned int phantom = FnvHashString("impulse_phantom");
		message = HASH_Checkpoint;
		definition = phantom;
	}
	triggers[index].SetupPhantom(index, definition, message, 0, triggerIndex);
	return definition;
}

void Race_GameTypePursuit::Init()
{
	m_timeLimit = 90.0f;
	m_timeLeft = 90.0f;
	m_tankStarted = 0;
	m_nodesOn = 0;
	m_entitiesReady = 0;
	memset(&m_impulseFormations, 0, 0x78);
	memset(&m_mineFormations, 0, 0x78);
	InitBarriers();
	ResetState();
}

void Race_GameTypePursuit::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(g_Pursuit_TuningFile));
	if (m_vehicle.m_dRCMode != 0 &&
		ResourceManager::FileExists(SlStringT<char>(g_Pursuit_VariantTuningFile)))
	{
		Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(g_Pursuit_VariantTuningFile));
	}
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(g_Pursuit_SoundBank), ::eResourceType_SoundBank, false);
}

// The mode's tuning sheet (the event's own in the world tour) and, for the tablet mode, every class and round's
// column of the tablet tuning.

void Race_GameTypePursuit::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(g_Pursuit_TuningFile));
	if (data != 0)
	{
		const char* sheet = "Pursuit_1_Tuning";
		const int event = GetWTEventId();
		if (event != -1)
		{
			sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
		}
		const unsigned int difficulty = GetWtEventDiff();
		excel.InitHashes();
		excel.m_base = static_cast<ExcelDataHeader*>(data);
		excel.FixupData();
		PopulateSetup(&excel, sheet, difficulty);
		ResetState();
	}
	if (m_vehicle.m_dRCMode == 0)
	{
		return;
	}
	ExcelData tablet;
	void* const tabletData = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(g_Pursuit_VariantTuningFile));
	if (tabletData == 0)
	{
		return;
	}
	tablet.Load(tabletData);
	Worksheet* const worksheet = tablet.GetWorksheet("WiiU_Pursuit_Tuning");
	if (worksheet == 0)
	{
		return;
	}
	for (int eventClass = 0; eventClass < 4; ++eventClass)
	{
		for (int round = 0; round < 3; ++round)
		{
			Column* const column = worksheet->GetColumnByIndex(eventClass * 3 + round);
			if (column == 0)
			{
				continue;
			}
			PursuitClassTuning& tuning = g_Race_GameTypePursuit_ClassTables[eventClass][round];
			tuning.m_badNickHealth = column->GetInt("BadNick_Health", 0);
			tuning.m_time = column->GetFloat("Time", 0.0f);
			tuning.m_startingLives = column->GetInt("Starting_Lives", 0);
			tuning.m_totalRounds = column->GetInt("Total_Rounds", 0);
			tuning.m_startingDistance = column->GetFloat("Starting_Distance", 0.0f);
			tuning.m_boostDistance = column->GetFloat("Boost_Distance", 0.0f);
			tuning.m_boostAcceleration = column->GetFloat("Boost_Acceleration", 0.0f);
			tuning.m_classCMinSpeed = column->GetFloat("Class_C_Min_Speed", 0.0f);
			tuning.m_classCMaxSpeed = column->GetFloat("Class_C_Max_Speed", 0.0f);
			tuning.m_classBMinSpeed = column->GetFloat("Class_B_Min_Speed", 0.0f);
			tuning.m_classBMaxSpeed = column->GetFloat("Class_B_Max_Speed", 0.0f);
			tuning.m_classAMinSpeed = column->GetFloat("Class_A_Min_Speed", 0.0f);
			tuning.m_classAMaxSpeed = column->GetFloat("Class_A_Max_Speed", 0.0f);
			tuning.m_classASMinSpeed = column->GetFloat("Class_AS_Min_Speed", 0.0f);
			tuning.m_classASMaxSpeed = column->GetFloat("Class_AS_Max_Speed", 0.0f);
			tuning.m_vehicleSkill = column->GetFloat("Vehicle_Skill", 0.0f);
			tuning.m_vehicleTargetDistance = column->GetFloat("Vehicle_Target_Distance", 0.0f);
			tuning.m_attackTimeMin = column->GetFloat("Attack_Time_Min", 0.0f);
			tuning.m_attackTimeMax = column->GetFloat("Attack_Time_Max", 0.0f);
			tuning.m_endRoundTimeBonus = column->GetFloat("EndRound_Time_Bonus", 0.0f);
			tuning.m_ghostHealth = column->GetInt("Ghost_Health", 0);
			tuning.m_reloadTimeMine = column->GetFloat("Reload_Time_Mine", 0.0f);
			tuning.m_ammoMine = column->GetInt("Ammo_Mine", 0);
			tuning.m_fireDelayMine = column->GetFloat("Fire_delay_Mine", 0.0f);
			tuning.m_durationMine = column->GetFloat("Duration_Mine", 0.0f);
			tuning.m_weaponHitsMine = column->GetInt("WeaponHits_Mine", 0);
			tuning.m_startDelayMine = column->GetFloat("StartDelay_Mine", 0.0f);
			tuning.m_reloadTimeBarrier = column->GetFloat("Reload_Time_Barrier", 0.0f);
			tuning.m_ammoBarrier = column->GetInt("Ammo_Barrier", 0);
			tuning.m_fireDelayBarrier = column->GetFloat("Fire_delay_Barrier", 0.0f);
			tuning.m_minGapsInBarrier = column->GetInt("Min_Gaps_in_Barrier", 0);
			tuning.m_maxGapsInBarrier = column->GetInt("Max_Gaps_in_Barrer", 0);
			tuning.m_randomBarrierGap = column->GetInt("Random_Barrier_Gap", 0);
			tuning.m_durationBarrier = column->GetFloat("Duration_Barrier", 0.0f);
			tuning.m_weaponHitsBarrier = column->GetInt("WeaponHits_Barrier", 0);
			tuning.m_startDelayBarrier = column->GetFloat("StartDelay_Barrier", 0.0f);
			tuning.m_reloadTimeImpulse = column->GetFloat("Reload_Time_Impulse", 0.0f);
			tuning.m_ammoImpulse = column->GetInt("Ammo_Impulse", 0);
			tuning.m_fireDelayImpulse = column->GetFloat("Fire_delay_Impulse", 0.0f);
			tuning.m_speedImpulse = column->GetFloat("Speed_Impulse", 0.0f);
			tuning.m_durationImpulse = column->GetFloat("Duration_Impulse", 0.0f);
			tuning.m_weaponHitsImpulse = column->GetInt("WeaponHits_Impulse", 0);
			tuning.m_startDelayImpulse = column->GetFloat("StartDelay_Impulse", 0.0f);
			tuning.m_fuelSize = column->GetInt("Fuel_size", 0);
		}
	}
}

void Race_GameTypePursuit::Reset()
{
	Race_GameTypeBase::Reset();
	ResetState();
}

// The racer's health goes up, a burst plays on the car and the pickup goes dark in the first free
// slot, to come back five seconds later (UpdatePickups).
void Race_GameTypePursuit::LocalTimePickupUsed(Racer* racer, TriggerPhantomInstanceNode* pickup)
{
	m_racerHealth[racer->m_index] += g_Race_GameTypePursuit_pickupHealth;
	GameEffectParticleSystem* const burst = static_cast<GameEffectParticleSystem*>(
		RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_PICKUP_01));
	if (burst != 0 && racer->GetEntity(::eVehicleType_Current) != 0)
	{
		burst->Reparent(racer->GetEntity(::eVehicleType_Current));
		burst->Restart();
		SlSimdMath::SlVector4 offset;
		SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, g_Race_GameTypePursuit_pickupBurstHeight, 0.0f)).Store(offset);
		burst->SetParticleSystemWorldTransform(offset, 0);
		burst->m_pRacer = racer;
		burst->Start(0.0f);
		burst->SetDuration(2.0f);
	}
	RacerAudio* const audio = static_cast<RacerAudio*>(racer->m_services.GetService(ServiceHash_RACERAUDIO));
	if (audio != 0)
	{
		SlStringT<char> event("Play_CollectPickup");
		audio->PlayAudioOnRacerEngine(event.AsChar());
	}
	for (unsigned int i = 0; i < kNumLineNodes; ++i)
	{
		TriggerPhantomInstanceNode* const used = m_usedPickups[i].m_pNode;
		if (used == 0 || used == pickup)
		{
			m_usedPickups[i].m_pNode = pickup;
			m_usedPickups[i].m_time = 5.0f;
			pickup->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			return;
		}
	}
}

// the time pickups that were used come back once their five seconds are up
void Race_GameTypePursuit::UpdatePickups(float dt)
{
	for (unsigned int i = 0; i < kNumLineNodes; ++i)
	{
		float& time = m_usedPickups[i].m_time;
		TriggerPhantomInstanceNode*& node = m_usedPickups[i].m_pNode;
		if (node == 0 || !(time > 0.0f))
		{
			continue;
		}
		time -= dt;
		if (time <= 0.0f)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			time = 0.0f;
			node = 0;
		}
	}
}

void Race_GameTypePursuit::RegisterWeaponHit(unsigned int racer, unsigned int weapon, unsigned int attack)
{
	switch (attack)
	{
	case RoundInfo::pursuitAttack_Mine:
		MineCollisionRacer(static_cast<int>(racer), static_cast<int>(weapon));
		++m_racerRecords[racer].m_hits;
		break;
	case RoundInfo::pursuitAttack_Barrier:
		BarrierCollision(static_cast<int>(racer), static_cast<int>(weapon));
		++m_racerRecords[racer].m_hits;
		break;
	case RoundInfo::pursuitAttack_Impulse:
		ImpulseCollisionRacer(static_cast<int>(racer), static_cast<int>(weapon));
		++m_racerRecords[racer].m_hits;
		break;
	case RoundInfo::pursuitAttack_Tank:
		PursuitCollisionRacer(static_cast<int>(racer), static_cast<int>(weapon));
		break;
	}
}

void Race_GameTypePursuit::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case kEvent_BarrierShot:
		BarrierCollisionWeapon(racer, value);
		++(&m_racerRecords[static_cast<unsigned int>(racer)])->m_shots;
		return;
	case ::eRaceModeEvent_GameWon:
		if (value != 0)
		{
			m_succeeded = 1;
		}
		Completed(racer);
		Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, ::eRaceModeEvent_GameWon, value, extra);
		return;
	case kEvent_Ignored:
		return;
	case kEvent_BarrierHit:
		BarrierCollision(racer, value);
		++(&m_racerRecords[static_cast<unsigned int>(racer)])->m_hits;
		return;
	case kEvent_WeaponShot:
		RegisterWeaponShot(static_cast<unsigned int>(racer), static_cast<unsigned int>(value), static_cast<unsigned int>(extra));
		return;
	case kEvent_WeaponHit:
		RegisterWeaponHit(static_cast<unsigned int>(racer), static_cast<unsigned int>(value), static_cast<unsigned int>(extra));
		return;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

// The chase camera: a new camera node (0.05 to 10000 m) at the origin looking straight down.

PursuitCamera::PursuitCamera()
{
	using namespace SlSimdMath;
	SlVec(0.0f, 1.0f, 0.0f, 1.0f).Store(m_up);
	SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(m_position);
	SlVec(0.0f, -1.0f, 0.0f, 1.0f).Store(m_lookAt);
}

void PursuitCamera::Update(float)
{
	using namespace SlSimdMath;
	// forward: the masked offset to the target, then side and up from the stored up vector
	const SlVec masked = _mm_andnot_ps(WMask().m,
		(SlVec(m_lookAt) - m_position).m);
	const SlVec forward = Normalise3(masked);
	const SlVec side = Normalise3(Cross3(SlVec(m_up), forward));
	const SlVec up = Normalise3(Cross3(forward, side));
	SlVector4 position = m_position;
	position.W() = 1.0f;
	SeInstanceCameraNode* const node = m_pCameraNode.Get();
	SlMatN(side, up, forward, SlSimdMath::SlVec(position)).Store(node->m_local);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_pCameraNode.Get()->m_initialMatrix, m_pCameraNode.Get()->m_local);
	}
	m_pCameraNode->m_fov = 45.0f;
	m_pCameraNode->m_nearPlane = 1.0f;
	m_pCameraNode->m_farPlane = 20000.0f;
}

void Race_GameTypePursuit::DoModeTutorial()
{
	ShowModeInitialTutorial(TUTORIAL_PURSUIT_101);
}

int Race_GameTypePursuit::GetWTCriteria(int racer)
{
	return static_cast<int>(Succeeded(racer));
}

// the race events of the pursuit's triggers and weapons become race mode events (sent to every
// peer), the start event starts the game and a time pickup is used at once
void Race_GameTypePursuit::RaceEventInterface(int racer, int event, int value, void* data)
{
	if (RaceHandler::GetCar(racer) == 0)
	{
		return;
	}
	// (a trigger's second link, 0x68982E18 being a trigger event)
	const int weapon = data != 0 ? static_cast<int>(static_cast<TriggerPhantomInstanceNode*>(data)->m_linkUids[1]) : 0;
	switch (static_cast<unsigned int>(event))
	{
	case HASH_StartRace:
		StartGame();
		break;
	case ::kRaceEvent_BarrierShot:
		SendNetMessage_RaceModeEvent(racer, kEvent_BarrierShot, value, 0);
		break;
	case HASH_CollectAnObject:
		LocalTimePickupUsed(RaceHandler::GetCar(racer), static_cast<TriggerPhantomInstanceNode*>(data));
		break;
	case HASH_Checkpoint:
		SendNetMessage_RaceModeEvent(racer, kEvent_WeaponHit, value, weapon);
		break;
	case ::kRaceEvent_BarrierHit:
		SendNetMessage_RaceModeEvent(racer, kEvent_BarrierHit, value, 0);
		break;
	case HASH_TargetSmash:
		SendNetMessage_RaceModeEvent(racer, kEvent_WeaponShot, value, weapon);
		break;
	}
}

// the pursuit camera (made once) becomes the last viewport's camera unless it already has one
void Race_GameTypePursuit::SetPersuitCamera()
{
	PursuitCamera*& camera = m_vehicle.m_pCamera;
	if (camera == 0)
	{
		camera = new (0x10) PursuitCamera();
	}
	const int views = RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse;
	if (views >= 2)
	{
		const int viewport = views - 1;
		if (RaceHandler::m_pWorld->m_pCameraManager->IsAttachedToViewport(static_cast<CameraBase*>(camera)) < 0)
		{
			RaceHandler::m_pWorld->m_pCameraManager->SetDefaultGameCameraForViewport(viewport, static_cast<CameraBase*>(camera));
			RaceHandler::m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(viewport);
		}
	}
}

// InitPursuitEntities: the boss tank is instanced under the track (its root becomes the trigger's node) with its
// die, idle, on, idle 2 and icon-off animations, played once (options 2). The turret node is found, the tank node
// leaves the graph's first flag, and the ghost phantom is set up: outside DRC mode raised to 1.5 and flagged (8).
// Then the tank's physics body.
void Race_GameTypePursuit::InitPursuitEntities()
{
	static const unsigned int hash =
		FnvHashString("assets/default/gamemodes/scenes/bossnikwithguns_entity.mb:se_entity_root_bossnikwithguns.model");
	SeGraphNode* const track = static_cast<SeGraphNode*>(RaceHandler::m_pTrack->m_pRoot.Get());
	m_vehicle.m_trigger.m_animation.Instance(hash, track);
	m_vehicle.m_trigger.m_node = m_vehicle.m_trigger.m_animation.m_pRoot.Get();
	m_vehicle.m_trigger.m_animation.AddAnimation(g_DieAnimHash, 0);
	m_vehicle.m_trigger.m_animation.AddAnimation(g_WeaponIdleAnimHash, 0);
	m_vehicle.m_trigger.m_animation.AddAnimation(g_WeaponOnAnimHash, 0);
	m_vehicle.m_trigger.m_animation.AddAnimation(g_WeaponIdle02AnimHash, 0);
	m_vehicle.m_trigger.m_animation.AddAnimation(g_WeaponiconOffAnimHash, 0);
	m_vehicle.m_trigger.m_animation.m_options = GameEffectAnimation::kOption_KeepAlive;
	if (m_vehicle.m_trigger.m_node.Get() != 0)
	{
		m_vehicle.m_ownedNode = SePtr<SeInstanceTransformNode>(m_vehicle.m_trigger.m_node->FindNodeByName(
			"assets/default/gamemodes/scenes/bossnikwithguns_entity.mb:se_entity_root_bossnikwithguns|se_animator_bossnikwithguns|"
			"se_entity_root_bossnikwithguns|se_entity_tank_turret_rot.model"));
		SeNodeBase* const node = m_vehicle.m_trigger.m_node.Get();
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	if (m_vehicle.m_trigger.m_node.Get() == 0)
	{
		return;
	}
	m_vehicle.m_trigger.SetupPhantom(0, FnvHashString("pursuitghostphantom"), HASH_Checkpoint, 0, 6);
	if (m_vehicle.m_dRCMode == 0)
	{
		TriggerPhantomInstanceNode* const phantom = m_vehicle.m_trigger.m_phantom.Get();
		phantom->SignalDirty();
		phantom->m_bLocalChanged = 1;
		phantom->m_local.row[3].Y() = 1.5f;
		if (m_vehicle.m_trigger.m_phantom.Get() != 0)
		{
			m_vehicle.m_trigger.m_phantom->m_flags |= TriggerPhantomInstanceNode::kFlag_Weapon;
		}
	}
	m_vehicle.CreatePhysicsBody();
}

void Race_GameTypePursuit::CheckAttackHitByWeapon(TriggerPhantomInstanceNode* phantom)
{
	if (phantom != 0)
	{
		if ((phantom->m_racerHitMask & TriggerPhantomInstanceNode::kHitMask_Weapons) != 0)
		{
			const int launcher = GetRacerLaunchedWeapon(phantom);
			if (launcher >= 0 && RaceHandler::m_ppCar != 0 && launcher < RaceHandler::m_iNumCarsInRace)
			{
				const Racer* const racer = RaceHandler::m_ppCar[launcher];
				if (racer != 0)
				{
					RaceHandler::RaceEventInterface(racer->m_index, kEvent_HitByWeapon, phantom->m_linkUids[0], phantom);
				}
			}
		}
		SePtr<SeGraphNode> child = phantom->m_pFirstChild;
		while (child.Get() != 0)
		{
			if (child->DerivesFrom(TriggerPhantomInstanceNode::m_SE_RTTI))
			{
				TriggerPhantomInstanceNode* const below = static_cast<TriggerPhantomInstanceNode*>(child.Get());
				if ((below->m_racerHitMask & TriggerPhantomInstanceNode::kHitMask_Weapons) != 0)
				{
					const int launcher = GetRacerLaunchedWeapon(below);
					if (launcher >= 0 && RaceHandler::m_ppCar != 0 && launcher < RaceHandler::m_iNumCarsInRace)
					{
						const Racer* const racer = RaceHandler::m_ppCar[launcher];
						if (racer != 0)
						{
							RaceHandler::RaceEventInterface(racer->m_index, kEvent_HitByWeapon, below->m_linkUids[0], below);
						}
					}
				}
			}
			child = child->m_pNextSibling;
		}
	}
}

// The starlight folder ("Pursuit_2", found by name among the folders) is switched on (node flag 1).

void Race_GameTypePursuit::InitStarlight()
{
	const SePtr<SeInstanceNode> folder = SePtr<SeGraphNode >(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance("Pursuit_2"));
	SeInstanceNode* const node = folder.Get();
	if (node == 0)
	{
		return;
	}
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
}

// The gates give up their effect nodes and the mode resets before the pools go.
Race_GameTypePursuit::~Race_GameTypePursuit()
{
	ReleaseGateEffectNodes();
	ResetState();
}

// The constructor: no weapon UI; the vehicle set up for this mode, 90 seconds on the clock, the
// tank not started, the nodes off, the entities not ready, no formations; the barriers made and
// the state reset.
Race_GameTypePursuit::Race_GameTypePursuit()
{
	m_pWeaponUI = 0;
	m_vehicle.Init(this);
	m_timeLimit = 90.0f;
	m_timeLeft = 90.0f;
	m_tankStarted = 0;
	m_nodesOn = 0;
	m_entitiesReady = 0;
	memset(m_impulseFormations, 0, sizeof(m_impulseFormations));
	memset(m_mineFormations, 0, sizeof(m_mineFormations));
	InitBarriers();
	ResetState();
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypePursuit::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

// 0x007A9BA0 folded on PC with Race_GameTypeGrandPrixRace::UpdateCurrentPositions
void Race_GameTypePursuit::UpdateCurrentPositions(RacePosition* positions)
{
	this->::Race_GameTypeRace::UpdateCurrentPositions(positions);
}

void Race_GameTypePursuit::SetAccuracyImpulse(float)
{
}

void Race_GameTypePursuit::SetTrackDistanceMine(float)
{
}

void Race_GameTypePursuit::UpdateMineTarget(float)
{
}

void Race_GameTypePursuit::UpdateRocketTarget(float)
{
}

bool Race_GameTypePursuit::FullScreenHud(int)
{
	return false;
}

// the tank: started once it reaches its start position, then driven (and Bad Nik with the tablet
// GamePad); racers more than 500 units behind it for three seconds are out; then the racers' weapons
// are checked against its attacks
void Race_GameTypePursuit::UpdatePursuitLine(float dt)
{
	PursuitVehicle& tank = m_vehicle;
	if (m_tankStarted == 0)
	{
		if (tank.SetStartPos())
		{
			m_tankStarted = 1;
			tank.StartRace();
		}
		if (m_tankStarted == 0)
		{
			return;
		}
	}
	tank.Update(dt);
	if (m_vehicle.m_dRCMode != 0)
	{
		tank.GetBadNikCamera();
		tank.UpdateBadNik(dt);
	}
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
		for (unsigned int i = 0; i < numRacers; ++i)
		{
			if (CheckRacerElimination(i) != 0)
			{
				WaitEliminateRacer(dt, i);
			}
			else
			{
				ResetEliminateRacer(i);
			}
		}
	}
	CheckAttackHitByWeapon(m_vehicle.m_trigger.m_phantom.Get());
}

// the track objects are set up once the game nodes are on (SetupTrackObjects inlined); while
// racing everything updates, a pending bonus is scored half a second later, and the tablet GamePad
// mode keeps its camera
void Race_GameTypePursuit::ModeUpdate(float dt)
{
	Race_GameTypeTrackBase::ModeUpdate(dt);
	if (m_nodesOn != 0 && m_entitiesReady == 0)
	{
		InitMines();
		InitImpulse();
		InitPursuitEntities();
		CreateBarrierObjects();
		InitStarlight();
		m_entitiesReady = 1;
	}
	if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
	{
		return;
	}
	UpdateTime(dt);
	UpdateHud(dt);
	UpdateMines(dt);
	UpdateImpulses(dt);
	UpdateBarriers(dt);
	UpdatePickups(dt);
	UpdatePursuitLine(dt);
	if (m_scoreTimer >= 0.0f)
	{
		m_scoreTimer += dt;
		if (m_scoreTimer >= ScoringMoveSetup::WiiUPursuit::maxTimeToClassifyAsMultiKill)
		{
			SMS::MsgParam score(m_pendingScore);
			if (score.m_int != 0)
			{
				Racer* const first = RaceHandler::GetCar(0);
				if (first != 0)
				{
					first->HandleScoringMessage(HASH_Score_WiiupursuitEnemyhit, &score, 1);
				}
				m_pendingScore = 0;
				m_scoreTimer = -1.0f;
			}
		}
	}
	if (m_vehicle.m_dRCMode != 0)
	{
		SetPersuitCamera();
	}
}
