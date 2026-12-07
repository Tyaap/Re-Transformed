#include "ArenaObject.inl"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "CameraBase.inl"
#include "CharacterHashes.h"

#include "CameraManager.h"
#include "RaceHandler.h"
#include "Race_GameTypeBillyHatchet.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/HUDOverlay.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <new>
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "GameStringHashes.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"

#include "Libraries/Race/Source/CarRaceStats.h"
#include "GameCamera.h"
#include "SlInput/Common/SlInputDevice.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include <string.h>
#include "SePhysics/Common/SePhysicsManager.h"
#include <stdio.h>
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "RacerNavMarker.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/Race/Source/VehicleScalingService.h"

#include "RacerMarkerService.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "SlCore/Common/SlStringT.h"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "GameAudioManager.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/HUDInstance.h"
#include "Libraries/Race/Source/DisplayListNode.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include <math.h>

#include "SeRender/Common/SeCamera.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SeCore/Common/SePtrBase.h"

#include "Libraries/Race/Source/RacingGame/Race_GameTypeCaptureChao.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeRender/Common/SeEntity.h"
#include "WarningIndicatorService.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlBodyTimeStep;
namespace HUD { class Minimap_Item; }

namespace
{
	const int kPointsPerPlace = 10;

	const int kNumBallRacers = 5;
	const unsigned int kBallAlignment = 0x10;

	const unsigned int kBallChannel = 10;

	const unsigned int kNumViewports = 5;
	const float kRevivedMessageTime = 2.0f;

	const unsigned int kNumTables = 5;
	const int kVoice_Captured = 0x46;
	const unsigned int kVoiceId_Captured = 0x226;
	const float kStunTime = 2.0f;
	const float kCrushedMessageTime = 2.0f;

	const unsigned int kScene_Overlay = 0x8061479F;
	const float kRespotHeight = 4.0f;

	const unsigned int kScene_HUDOverlay = 0xE15264D8;
	const float kRespotDelay = 0.5f;

	const unsigned int kNumLinks = 8;

	const int kBH_NumEvents = 4;

	const float kBallStartSize = 0.5f;

	const int kMaxBallSizeIndex = 3;
	const unsigned int kGrowStream = 1;
}

static const char* SetupSpreadsheet = "GameData\\BillyHatcher_Tuning.dat"; // 0x00B8AC7C  "GameData\\BillyHatcher_Tuning.dat"
extern const char* g_BillyHatchet_BallEntityPath = "assets/default/gamemodes/scenes/monkeyball_red_entity.mb:se_entity_monkeyball_red.model";                                   // 0x00B8AC74
extern const char* g_BillyHatchet_BananaEntityPath = "assets/default/gamemodes/scenes/monkeyball_banana_entity.mb:se_entity_monkeyball_banana.model";                         // 0x00B8AC78 ("assets/default/gamemodes/scenes/monkeyball_banana_entity.mb:se_entity_monkeyball_banana.model")
extern const char* g_BillyHatchet_SoundBank = "MonkeyBall.bnk";             // 0x00B8AC80  "MonkeyBall.bnk"

// CaptureRacer (once the capture delay has passed the mode time, for a racer not yet out): the racer goes
// non-solid, reacts (React_FailedStunt) and shouts (voice 0x46 / 0x226), the announcer calls the character's
// name (from a table of 33 pairs), it is stunned (status 0x80, 2 s), squashed (scale 1, 0.5, 1), its nav marker
// points at itself and it is disabled; a capture effect (0x9715AB19) plays on its node. It is out; the ball
// grows; its counters in the five per-racer tables (0x14 bytes a table) are cleared; every viewport shows
// "MB_CRUSHED" with its name and, when one chaser is left, that chaser scores HASH_Score_MonkeyballLastmanstanding.

struct BillyHatchetShout
{
	unsigned int m_character;
	unsigned int m_shout;
};
BillyHatchetShout g_BillyHatchet_CaptureShouts[0x21] = {
	{ HASH_segabot, 0x7F53118 },
	{ HASH_aiai, HASH_aiai_Crushed },
	{ HASH_alexkidd, 0xCE91F065u },
	{ HASH_amigo, HASH_amigo_Crushed },
	{ HASH_amy, HASH_amy_Crushed },
	{ HASH_avatar, 0xF6DA8F3Fu },
	{ HASH_bdjoe, HASH_bdjoe_Crushed },
	{ HASH_beat, 0xD337EA36u },
	{ HASH_danicapatrick, HASH_danicapatrick_Crushed },
	{ HASH_eggman, 0x4041984C },
	{ HASH_footballmanager, 0xB5334653u },
	{ HASH_gilius, 0xA681814Au },
	{ HASH_gum, 0x8651EE38u },
	{ HASH_knuckles, HASH_knuckles_Crushed },
	{ HASH_meemee, HASH_meemee_Crushed },
	{ HASH_metalsonic, HASH_metalsonic_Crushed },
	{ HASH_mii, HASH_mii_Crushed },
	{ HASH_nights, HASH_nights_Crushed },
	{ HASH_pudding, HASH_pudding_Crushed },
	{ HASH_reala, 0xA6963E44u },
	{ HASH_shadow, 0x95998009u },
	{ HASH_joemusashi, 0x81B2A02Fu },
	{ HASH_shogun, 0xA17EE4AEu },
	{ HASH_sonic, 0xC3814743u },
	{ HASH_tails, HASH_tails_Crushed },
	{ HASH_teamfortress, HASH_teamfortress_Crushed },
	{ HASH_ulala, HASH_ulala_Crushed },
	{ HASH_vyse, HASH_vyse_Crushed },
	{ HASH_wreckitralph, 0x2908A5E },
	{ Hash("winter"), Hash("winter_Crushed") },
	{ Hash("summer"), Hash("summer_Crushed") },
	{ Hash("yogscast"), Hash("yogscast_Crushed") },
	{ Hash("dragon"), Hash("dragon_Crushed") }
};                // 0x00B8ACA0

extern const SlSimdMath::SlVector4 g_SlVector4_ZeroPoint(0.0f, 0.0f, 0.0f, 1.0f);   // 0x00A219D0  (0, 0, 0, 1)

BallPhysics::~BallPhysics()
{
	m_pSphere = 0;
}

void Race_GameTypeBillyHatchet::Kill()
{
	Ball* const ball = m_pBall;
	if (ball != 0)
	{
		delete ball;
		m_pBall = 0;
	}

	// give the controlling racer's user its control options back
	if (m_pControlRacer != 0)
	{
		::User* const user = m_pControlRacer->m_pUser;
		if (user != 0)
		{
			user->m_controlOptions.m_tiltOn = m_savedTiltOn;
			m_pControlRacer->m_pUser->m_controlOptions.m_invertFlight = m_savedInvertFlight;
			m_pControlRacer = 0;
		}
	}
}

unsigned int Race_GameTypeBillyHatchet::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int viewer)
{
	return Race_GameTypeBase::UpdateMiniMapIcons(items, maxItems, viewer);
}

void Race_GameTypeBillyHatchet::ProcessVehicleTovehicleCollision(Racer*, Racer*)
{
}

// 0x008A9F60 folded on PC with Race_GameTypeJetSetTag::LoadedInit
void Race_GameTypeBillyHatchet::LoadedInit()
{
	SetupLoadInit();
}

// 0x007A3F40 folded into Race_GameTypeBattle::GetInterestedInVehicularCollision on PC (identical code)
int Race_GameTypeBillyHatchet::GetInterestedInVehicularCollision()
{
	return m_interestedInVehicularCollision != 0 && m_ghostHitTimer <= 0.0f;
}

// positions follow the scores; racers that are out go last
void Race_GameTypeBillyHatchet::UpdateCurrentPositions(RacePosition* positions)
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	for (int i = 0; i < numRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace && RaceHandler::m_ppCar[i] != 0)
		{
			if (m_out[i] == 0)
			{
				positions[i].m_key = static_cast<float>(m_scores[i]);
			}
			else
			{
				positions[i].m_key = -1.0f;
			}
			positions[i].m_racer = i;
		}
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

void Race_GameTypeBillyHatchet::SetGameOver()
{
	Racer* const player = (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0) ? RaceHandler::m_ppCar[0] : 0;
	if (player != 0)
	{
		const int view = static_cast<int>(player->m_view);
		CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
		if (view >= 0 && view < cameras->m_numViewsInUse)
		{
			CameraBase* const camera = player->m_pGameCamera;
			if (camera != 0 && cameras->IsAttachedToViewport(camera) < 0)
			{
				RaceHandler::m_pWorld->m_pCameraManager->SetDefaultGameCameraForViewport(view, camera);
				RaceHandler::m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(view);
			}
		}
	}
	RaceHandler::UpdateCurrentPositions();
	int points = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int racer = RaceHandler::m_pRacePositions[i].m_racer;
		RaceHandler::GetCar(racer)->m_pRacerStats->m_finishTime = static_cast<float>(points);
		SlDebugPrintfNoLevel("Adding Racer %u finisher. SetGameOver().\n", racer);
		RaceHandler::AddFinisher(RaceHandler::m_pRacePositions[i].m_racer, ::eFinishReason_Finished);
		points += kPointsPerPlace;
	}
	RaceHandler::m_bDontEstimateTimes = 1;
	m_clock = 0.0f;
	SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
}

// SetupCamera: the ball's camera becomes the first player's view's game camera, unless it is
// attached to a viewport already.
void Race_GameTypeBillyHatchet::SetupCamera(CameraBase* camera)
{
	if (camera == 0)
	{
		return;
	}
	int view = 0;
	if (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0 && RaceHandler::m_ppCar[0] != 0)
	{
		view = static_cast<int>(RaceHandler::m_ppCar[0]->m_view);
	}
	CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
	if (cameras->IsAttachedToViewport(camera) < 0)
	{
		RaceHandler::m_pWorld->m_pCameraManager->SetDefaultGameCameraForViewport(view, camera);
		RaceHandler::m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(view);
	}
}

void Race_GameTypeBillyHatchet::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
	{
		int enabled = 0;
		Racer* last = 0;
		for (int i = 0; i < kNumBallRacers; ++i)
		{
			if (i == 0)
			{
				continue;
			}
			Racer* const other = RaceHandler::GetCar(i);
			if (other != 0 && other->GetEnabled() != 0)
			{
				++enabled;
				last = other;
			}
		}
		if (enabled == 1)
		{
			last->HandleScoringMessage(HASH_Score_EndingMonkeyballSolesurvivor, 0, 1);
		}
		HUD::HUDOverlay::GetInstance()->Destroy();
	}
	break;
	case ::eRaceModeEvent_Mode1:
	case ::eRaceModeEvent_Mode2:
	case ::eRaceModeEvent_Mode3:
	case ::eRaceModeEvent_Mode4:
	case ::eRaceModeEvent_Mode5:
	case ::eRaceModeEvent_Mode6:
		return;
	default:
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

void Race_GameTypeBillyHatchet::OnNetMessage_Respot(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	// (the ball's driver, racer 0, pays nothing)
	const int index = racer->m_index;
	if (index == 0)
	{
		return;
	}
	const int difficulty = g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty;
	int& score = m_scores[index];
	score -= m_events[difficulty].m_respawnPenalty;
	if (score < 0)
	{
		m_scores[index] = 0;
	}
}

void Race_GameTypeBillyHatchet::UpdateNavigationMarkers()
{
	const int count = RaceHandler::m_iNumActiveRacers;
	const int* const out = m_out;
	for (int i = 0; i < count; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		RacerMarkers::RacerMarkerService* const targets = static_cast<RacerMarkers::RacerMarkerService*>(racer->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
		if (targets != 0)
		{
			if (i == 0)
			{
				continue;
			}
			for (int j = 0; j < count; ++j)
			{
				targets->m_canTarget[j] = (j == 0 || out[j] == 1);
			}
		}
		if (i == 0)
		{
			continue;
		}
		RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
		if (marker == 0)
		{
			continue;
		}
		if (out[i] == 0)
		{
			marker->Enable(0, 0, 0);
		}
		else
		{
			marker->SetTargetPosn(racer->GetPhysPosition(), 0);
			racer->HandleInputHandBrake(1.0f);
		}
	}
}

int Race_GameTypeBillyHatchet::HasBallWon()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && !racer->IsDRCPlayer() && m_out[i] == 0)
		{
			return 0;
		}
	}
	return 1;
}

// the ball's physics body, from the physics allocator
BallPhysics* CreateBallPhysics()
{
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(0x300, 0x10);
	return new (memory) BallPhysics();
}

void Ball::StartRespot()
{
	if (!(m_respotTimer <= 0.0f))
	{
		return;
	}
	m_respotTimer = kRespotDelay;
	const Racer* const first = RaceHandler::GetCar(0);
	const int view = first == 0 ? 0 : static_cast<int>(first->m_view);
	const HUD::DisplayListNode* const window = RaceHandler::m_pWorld->m_pHUDManager->m_instances[view]->m_displayList.Get();
	const unsigned int layer = window == 0 ? 0 : window->m_renderList;
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(kScene_HUDOverlay, true, layer);
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())
		->PlayObjectAnimByHash(kScene_Overlay, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
	GameAudioManager* const audio = RaceHandler::m_pWorld->m_pAudioManager;
	audio->Play2DSound(static_cast<unsigned int>(SlAudio_Wwise::GetIDFromString("Play_ASN_Shutter")), 0, 0);
}

void Ball::Respot()
{
	m_respotPosition = m_position;
	(SlSimdMath::SlVec(0.0f, kRespotHeight, 0.0f, 0.0f) + SlSimdMath::SlVec(m_respotPosition)).Store(m_respotPosition);
	const SlSimdMath::SlVec respot(m_respotPosition);
	respot.Store(m_spawnPosition);
	respot.Store(m_matrix.row[3]);
	if (m_pNode.Get() != 0)
	{
		BallPhysics* const body = m_pBody;
		SlSimdMath::SlMatrix4 matrix;
		matrix.row[0] = body->m_worldTransform.row[0];
		matrix.row[1] = body->m_worldTransform.row[1];
		matrix.row[2] = body->m_worldTransform.row[2];
		matrix.row[3] = m_spawnPosition;
		body->SetWorldTransform(matrix);
		m_pBody->SetLinearVelocity(SlSimdMath::SlVector4(SlSimdMath::SlVec(g_SlVector4_Zero)));
		m_pBody->SetAngularVelocity(SlSimdMath::SlVector4(SlSimdMath::SlVec(g_SlVector4_Zero)));
		m_respotted = 1;
		GameEffect* const effect = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_Eliminated_01);
		if (effect != 0)
		{
			effect->Reparent(m_pNode.Get());
			effect->Restart();
		}
	}
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())
		->PlayObjectAnimByHash(kScene_Overlay, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
}

void Ball::UpdateCamera(float dt)
{
	using namespace SlSimdMath;
	if (m_pCamera == 0)
	{
		return;
	}
	const float rollChange = m_wantedRoll - m_roll;
	if (rollChange < -0.001f || rollChange > 0.001f)
	{
		m_roll = dt * rollChange + m_roll;
	}
	const float heightChange = m_wantedHeight - m_height;
	if (heightChange < -0.001f || heightChange > 0.001f)
	{
		m_height = dt * heightChange + m_height;
	}
	const SlVec direction = Lerp(SlVec(m_viewDirection), SlVec(m_groundNormal), dt * 5.0f);
	direction.Store(m_viewDirection);
	const float halfHeight = m_height * 0.5f;
	const SlVec d(m_viewDirection);
	const SlVec across = Normalise3(Cross3(d, Cross3(SlVec(m_up), d)));
	const SlVec anchor = SlVec::Splat(2.0f) * d + SlVec(m_pBody->m_shapeTransform.row[3]);
	SlVec step = across * SlVec::Splat(-m_roll) + SlVec::Splat(halfHeight) * d;
	if (m_respotted != 0)
	{
		m_respotted = 0;
		anchor.Store(m_pCamera->m_position);
		anchor.Store(m_pCamera->m_lookAt);
	}
	else
	{
		step = (step + anchor) - SlVec(m_pCamera->m_position);
		LengthSq3(step);                                                    // computed and unused, as compiled
		step = step * SlVec::Splat(dt * 9.0f);
	}
	const SlVec behind = anchor - SlVec(m_pCamera->m_lookAt);
	const double kFollowScale = 1.1f;                                   // widened float literal, squared in double
	float follow = static_cast<float>(LengthSq3(behind).X() / (kFollowScale * kFollowScale));
	if (follow > 0.01f)
	{
		if (follow > 1.0f)
		{
			follow = 1.0f;
		}
		SlVector4& target = m_pCamera->m_lookAt;
		(SlVec::Splat(follow * 7.0f * dt) * behind + SlVec(target)).Store(target);
	}
	SlVector4& position = m_pCamera->m_position;
	(step + SlVec(position)).Store(position);
	m_pCamera->Update(dt);
}

void Race_GameTypeBillyHatchet::HUDUpdate(float dt, unsigned int)
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		const unsigned int view = racer->m_view;
		if (m_openPanel != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SHOW, view, 0, 0);
			HUD::MsgParam label(static_cast<int>(Hash("BANANAS_LEFT_AMOUNT")));
			if (i == 0)
			{
				label.m_int = Hash("TARGETS_LEFT_AMOUNT");
			}
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_TEXT, racer->m_view, &label, 1);
			HUD::MsgParam colour(static_cast<int>(0xFFFFE300));
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_RGB, racer->m_view, &colour, 1);
			HUD::MsgParam off(0);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_PURSUIT_ICON_SHOW, racer->m_view, &off, 1);
		}
		const HUD::MsgParam clock[4] = { HUD::MsgParam(m_clock), HUD::MsgParam(30.0f), HUD::MsgParam(0.0f), HUD::MsgParam(0.0f) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view, clock, 4);
		HUD::MsgParam count;
		if (i == 0)
		{
			count.m_int = 0;
			for (int other = 0; other < RaceHandler::m_iNumActiveRacers; ++other)
			{
				if (other != 0 && m_out[other] == 0)
				{
					++count.m_int;
				}
			}
		}
		else
		{
			count.m_int = m_scores[i];
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_COUNT, racer->m_view, &count, 1);
	}
	if (m_openPanel != 0)
	{
		m_openPanel = 0;
		m_urgent = 0;
	}
	if (m_clock <= 30.0f)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer == 0 || racer->m_view == Racer::kNoView)
			{
				continue;
			}
			if (m_urgent == 0)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
			}
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW_TEXT, racer->m_view, 0, 0);
		}
		m_urgent = 1;
	}
	switch (m_introState)
	{
	case kIntroState_Start:
	case kIntroState_Shown:
		m_introState = kIntroState_Idle;
		break;
	case kIntroState_Show:
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->m_view != Racer::kNoView)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SHOW, racer->m_view, 0, 0);
			}
		}
		m_introState = kIntroState_Shown;
		break;
	}
	HUD::HUDOverlay::GetInstance()->Update(dt);
}

// The egg body's collision sphere: set to the radius, or first made (from the physics allocator,
// collision group 0x10, mask 0x1816) and put in a shape group (the same group and mask, given 0.3 and 1)
// that becomes the body's shape (SetShape).

void BallPhysics::SetBall(float radius)  // 0x0079D130
{
	SlCollShapeSphere*& sphere = m_pSphere;
	if (sphere != 0)
	{
		sphere->m_radius = radius;
		return;
	}
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(0xE0, 0x10);
	sphere = new (memory) SlCollShapeSphere();
	sphere->m_radius = radius;
	sphere->m_collisionType = CollisionTypes_Racer;
	sphere->m_collisionFlags = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Racer | CollisionTypes_PursuitVehicle | CollisionTypes_Trigger;
	void* const groupMemory = SlPhysicsAllocator::ms_pAllocateFunc(0x120, 0x10);
	SlCollShapeGroup* const group = new (groupMemory) SlCollShapeGroup();
	if (group == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4 identity;
	SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(identity.row[0]);
	SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(identity.row[1]);
	SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(identity.row[2]);
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(identity.row[3]);
	group->AddShape(identity, sphere);
	group->m_collisionType = CollisionTypes_Racer;
	group->m_collisionFlags = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Racer | CollisionTypes_PursuitVehicle | CollisionTypes_Trigger;
	group->SetAllShapesMaterialProperties(0.3f, 1.0f);
	SetShape(group);
}

// The ball's body: made visible to the broad phase, added to the physics world as a dynamic
// body at (0, 1, 0), at rest and asleep in state 3, with mass 100, its bounce values (0.8 /
// 0.25), radius 4 and the name "Ball".

void BallPhysics::InitBall()
{
	if ((m_stateFlags & kState_Active) == 0)
	{
		m_stateFlags |= kState_Active;
		UpdateSAPVisibility(1);
	}
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->AddDynamicBody(this);
	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::SlMat(SlSimdMath::SlVec(SlSimdMath::cXAxis), SlSimdMath::SlVec(SlSimdMath::cYAxis), SlSimdMath::SlVec(SlSimdMath::cZAxis), SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 1.0f)).Store(matrix);
	SetWorldTransformInternal(matrix, 1);
	SlSimdMath::CopyMatrix(m_previousTransform, m_bodyTransform);
	ResetConstraints();
	m_useGravity = 1;
	SetLinearVelocity(SlSimdMath::SlVector4(SlSimdMath::SlVec(g_SlVector4_Zero)));
	m_angularDamping = 0.25f;
	m_linearDamping = 0.8f;
	SetSleepState(kSleep_Held);
	SetMass(100.0f);
	m_inverseMassScale = 4.0f;
	SetName("Ball");
}

void Ball::OnPreSolveSetup(SlCollisionResult* result, const SlBodyTimeStep&)
{
	if (result == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		const SlCollisionPoint& point = result->m_points.m_pData[i];
		const unsigned int materials = point.m_material[0];
		if ((materials & 1) != 0)
		{
			const SlSimdMath::SlVec normal(point.m_normal);
			m_groundTimer = 0.1f;
			normal.Store(m_groundNormal);
		}
		if ((materials & 0x20) != 0)
		{
			m_position = m_safePosition;
			StartRespot();
		}
	}
}

// StartSetupLoad reloads the tuning file each time and loads the mode's sound bank (resource
// type 5) once.
void Race_GameTypeBillyHatchet::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(g_BillyHatchet_SoundBank),
		::eResourceType_SoundBank, false);
}

// SetupLoadInit reads the "BillyHatcher_Events" sheet of the tuning file: four columns, one per event (0x34
// bytes each): the time limit, target score, ball top speed and growth per hit, the revive bonus, revive time,
// banana respawn time, respawn penalty, the squared warning distance and the four ball sizes (the float values
// stored truncated to ints).
void Race_GameTypeBillyHatchet::SetupLoadInit()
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
	Worksheet* const sheet = excel.GetWorksheet("BillyHatcher_Events");
	if (sheet == 0 || sheet->m_columnCount != kBH_NumEvents)
	{
		return;
	}
	for (int event = 0; event < kBH_NumEvents; ++event)
	{
		Column* const column = sheet->GetColumnByIndex(event);
		if (column == 0)
		{
			continue;
		}
		BillyHatchetEventSetup& setup = m_events[event];
		setup.m_ballGrowPerHit = column->GetInt("Ball_grow_per_hit", 0);
		setup.m_ballTopSpeed = column->GetInt("Ball_top_speed", 0);
		setup.m_targetScore = column->GetInt("Target_score", 0);
		setup.m_timeLimit = column->GetInt("Time_limit", 0);
		setup.m_reviveBonus = column->GetInt("Revive_Bonus", 0);
		setup.m_reviveTime = column->GetFloat("Revive_Time", 0.0f);
		setup.m_bananaRespawn = column->GetFloat("Banana_Respawn", 0.0f);
		setup.m_respawnPenalty = column->GetInt("Respawn_Penalty", 0);
		const float warning = column->GetFloat("Warning_Distance", 0.0f);
		setup.m_warningDistanceSq = warning * warning;
		setup.m_ballSizes[0] = column->GetFloat("Ball_Size_0", 0.0f);
		setup.m_ballSizes[1] = column->GetFloat("Ball_Size_1", 0.0f);
		setup.m_ballSizes[2] = column->GetFloat("Ball_Size_2", 0.0f);
		setup.m_ballSizes[3] = column->GetFloat("Ball_Size_3", 0.0f);
	}
}

// the arena objects destroyed, and the ball's node out of the graph and let go
void Race_GameTypeBillyHatchet::DestroyArena()
{
	for (int i = 0; i < m_numArenaObjects; ++i)
	{
		m_arenaObjects[i].Destroy();
	}
	Ball* const ball = m_pBall;
	if (ball != 0 && ball->m_pNode.Get() != 0)
	{
		ball->m_pNode.Get()->RemoveFromGraph(1);
		ball->m_pNode = static_cast<SeInstanceTransformNode*>(0);
	}
}

// the ball's camera: a new camera node (0.05 to 10000 m) at the origin looking straight down
BallCamera::BallCamera()
{
	using namespace SlSimdMath;
	SlVec(0.0f, 1.0f, 0.0f, 1.0f).Store(m_up);
	SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(m_position);
	SlVec(0.0f, -1.0f, 0.0f, 1.0f).Store(m_lookAt);
}

void BallCamera::Update(float)
{
	using namespace SlSimdMath;
	const SlVec position(m_position);
	const SlVec forward = Normalise3(ClearW(SlVec(m_lookAt) - position));
	const SlVec side = Normalise3(Cross3(SlVec(m_up), forward));
	const SlVec up = Normalise3(Cross3(forward, side));
	SeInstanceCameraNode* const node = m_pCameraNode.Get();
	SlMat(side, up, forward, SetW(position, SlVec(1.0f, 1.0f, 1.0f, 1.0f))).Store(node->m_local);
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

// the ball at the start of a game: its camera made when missing, the difficulty's first ball
// size, upright at the position with the body still
void Ball::Reset(const SlSimdMath::SlVector4& position)
{
	using namespace SlSimdMath;
	if (m_pCamera == 0)
	{
		m_pCamera = new (0x10) BallCamera();
	}
	const float start = -9.0f;
	m_baseRoll = start;
	SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(m_orientation);
	const int difficulty = g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty;
	const float size = m_pMode->m_events[difficulty].m_ballSizes[0];
	SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_up);
	SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_heading);
	m_wantedSize = size;
	m_wantedHeight = size * m_heightFactor;
	m_wantedRoll = start;
	m_size = m_wantedSize;
	m_height = m_wantedHeight;
	m_roll = start;
	SlMat(SlVec(1.0f, 0.0f, 0.0f, 0.0f), SlVec(0.0f, 1.0f, 0.0f, 0.0f), SlVec(0.0f, 0.0f, 1.0f, 0.0f),
		SlVec(0.0f, 0.0f, 0.0f, 1.0f)).Store(m_matrix);
	m_matrix.row[3] = position;
	m_respotPosition = position;
	if (m_pBody != 0)
	{
		SlVector4 still;
		SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(still);
		m_pBody->SetWorldTransform(m_matrix);
		m_pBody->SetAngularVelocity(still);
		m_pBody->SetLinearVelocity(still);
	}
	m_safePosition = position;
}

// the body (radius 1.2, listened to by the ball) on first use; no respot pending
bool Ball::init()
{
	if (m_pBody == 0)
	{
		m_pBody = CreateBallPhysics();
		if (m_pBody != 0)
		{
			m_pBody->SetBall(1.2f);
			m_pBody->InitBall();
			m_pBody->SetCollisionListener(this);
		}
	}
	m_respotTimer = 0.0f;
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(m_position);
	return true;
}

// a new ball: small (0.2), no mode, body or camera yet, looking along y
Ball::Ball()
{
	using namespace SlSimdMath;
	m_scale = 0.2f;
	m_pMode = 0;
	m_groundTimer = 0.0f;
	m_pBody = 0;
	m_pCamera = 0;
	m_heightFactor = 1.1f;
	SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_viewDirection);
	SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_groundNormal);
	SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(m_position);
}

Ball::~Ball()
{
	BallPhysics*& body = m_pBody;
	if (body != 0)
	{
		body->SetActive(0);
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(body);
		BallPhysics* const removed = body;
		if (removed != 0)
		{
			removed->~BallPhysics();
			SlPhysicsAllocator::ms_pFreeFunc(removed);
		}
		body = 0;
	}
	// the node (m_pNode) releases itself
}

// Move (with its node, body and camera): a pending respot counts down; outside racing (situation 4) the body is
// frozen (flag 4 of its flags) and the input ignored. The input pushes the egg in the camera's frame flattened
// against the ground normal: forward and sideways impulses, forty times the frame time and scaled by the body's
// value, at its centre. The body's orientation is kept as a quaternion; the flat direction it last moved in
// (from its last position) bends the egg's up towards it. The size eases to the wanted one (two per second) and
// resizes the collision sphere (half of it); the node takes the body's matrix with its rows scaled by the size
// times its value. The first car is then put at the egg, facing the camera's flattened direction.
void Ball::Move(float dt, float forward, float sideways)
{
	SeInstanceTransformNode* const node = m_pNode.Get();
	BallPhysics* const body = m_pBody;
	const BallCamera* const camera = m_pCamera;
	if (node == 0 || body == 0 || camera == 0)
	{
		return;
	}
	if (m_respotTimer > 0.0f)
	{
		m_respotTimer -= dt;
		if (m_respotTimer <= 0.0f)
		{
			Respot();
			m_respotTimer = 0.0f;
		}
	}
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		body->m_stateFlags &= ~SlBody::kState_Static;
	}
	else
	{
		body->m_stateFlags |= SlBody::kState_Static;
		forward = 0.0f;
		sideways = 0.0f;
	}
	if (m_groundTimer > 0.0f)
	{
		m_groundTimer -= dt;
	}
	using namespace SlSimdMath;
	const SlVec ground(m_groundNormal);
	const SlVec view = SlVec(camera->m_position) - camera->m_lookAt;
	const SlVec flat = Normalise3(view - Dot3Splat(ground, view) * ground);
	if (LengthSq3(flat).X() > SlVec(_mm_set_ss(0.01f)).X())
	{
		const SlVec side = Normalise3(Cross3(SlVec(m_groundNormal), flat));
		const SlVec direction = side * SlVec::Splat(forward) + SlVec::Splat(-sideways) * flat;
		const float mass = m_pBody->m_mass;
		const SlVector4 impulse = SlVec::Splat(mass) * direction * SlVec::Splat(dt * 40.0f);
		m_pBody->ApplyBodyWorldImpulse(impulse, g_SlVector4_Zero);
	}

	// the body's orientation as a quaternion
	BallPhysics* const moving = m_pBody;
	{
		SlSimdMath::SlVector4 q;
		{
			const float m00 = moving->m_shapeTransform.row[0].X(), m01 = moving->m_shapeTransform.row[0].Y(), m02 = moving->m_shapeTransform.row[0].Z();
			const float m10 = moving->m_shapeTransform.row[1].X(), m11 = moving->m_shapeTransform.row[1].Y(), m12 = moving->m_shapeTransform.row[1].Z();
			const float m20 = moving->m_shapeTransform.row[2].X(), m21 = moving->m_shapeTransform.row[2].Y(), m22 = moving->m_shapeTransform.row[2].Z();
			const float trace = m22 + m00 + m11;
			if (trace > 0.0f)
			{
				const float root = sqrtf(trace + 1.0f);
				const float k = 0.5f / root;
				q.X() = k * (m12 - m21);
				q.Y() = (m20 - m02) * k;
				q.Z() = (m01 - m10) * k;
				q.W() = 0.5f * root;
			}
			else if (m11 < m00 && m22 < m00)
			{
				const float root = sqrtf(((m00 + 1.0f) - m11) - m22);
				const float k = 0.5f / root;
				q.X() = root * 0.5f;
				q.Y() = k * (m10 + m01);
				q.Z() = (m02 + m20) * k;
				q.W() = (m12 - m21) * k;
			}
			else if (m11 > m22)
			{
				const float root = sqrtf(((m11 + 1.0f) - m00) - m22);
				const float k = 0.5f / root;
				q.X() = k * (m10 + m01);
				q.Y() = root * 0.5f;
				q.Z() = (m21 + m12) * k;
				q.W() = (m20 - m02) * k;
			}
			else
			{
				const float root = sqrtf(((m22 + 1.0f) - m00) - m11);
				const float k = 0.5f / root;
				q.X() = k * (m02 + m20);
				q.Y() = (m21 + m12) * k;
				q.Z() = root * 0.5f;
				q.W() = (m01 - m10) * k;
			}
		}
		SlVec(q[0], q[1], q[2], q[3]).Store(m_orientation);
	}

	// the flat direction moved in since the last frame bends the egg's up towards it
	SlVector4& last = m_respotPosition;
	const SlVec position(moving->m_shapeTransform.row[3]);
	SlVector4 moved = SlVec(last) - position;
	moved.Y() = 0.0f;
	position.Store(last);
	const SlVec direction = Normalise3(SlVec(moved));
	if (LengthSq3(direction).X() > 0.01f)
	{
		direction.Store(m_heading);
	}
	const SlVec heading(m_heading);
	if (Dot3(heading, SlVec(m_up)).X() < 0.9999f)
	{
		(SlVec::Splat(dt + dt) * heading + m_up).Store(m_up);
		Normalise3(SlVec(m_up)).Store(m_up);
	}

	// the size
	const float grow = m_wantedSize - m_size;
	if (!(grow < 0.001f) || !(grow > -0.001f))
	{
		m_size = dt * 1000.0f * 0.002f * grow + m_size;
		m_pBody->SetBall(m_size * 0.5f);
	}

	// the node takes the body's matrix, scaled
	SlMatrix4& matrix = m_matrix;
	CopyMatrix(matrix, m_pBody->m_worldTransform);
	for (int i = 0; i < 3; ++i)
	{
		(SlVec::Splat(m_size * m_scale) * matrix.row[i]).Store(matrix.row[i]);
	}
	SeInstanceTransformNode* const target = m_pNode.Get();
	SlSimdMath::CopyMatrix(target->m_local, matrix);
	target->m_bLocalChanged = 1;
	target->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_pNode.Get()->m_initialMatrix, m_pNode.Get()->m_local);
	}

	// the first car rides with the egg
	if (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0 || RaceHandler::m_ppCar[0] == 0)
	{
		return;
	}
	if (!(LengthSq3(flat).X() > SlVec(_mm_set_ss(0.01f)).X()))
	{
		return;
	}
	const SlVec up(m_groundNormal);
	SlMatrix4R transform;
	Cross3(up, flat).Store(transform.row[0]);
	up.Store(transform.row[1]);
	flat.Store(transform.row[2]);
	SlVec(matrix.row[3]).Store(transform.row[3]);
	RaceHandler::m_ppCar[0]->ResetAtTransform(last, transform.AsMatrix4(), 0, 0, 0, 0);
}

// The arena goes, the HUD overlay is destroyed and freed, and every racer the mode disabled is back.
Race_GameTypeBillyHatchet::~Race_GameTypeBillyHatchet()
{
	DestroyArena();
	Kill();
	HUD::HUDOverlay* const overlay = HUD::HUDOverlay::m_Instance;
	if (overlay != 0)
	{
		delete overlay;
	}
	HUD::HUDOverlay::m_Instance = 0;
	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace && RaceHandler::m_ppCar[i] != 0)
		{
			RaceHandler::m_ppCar[i]->SetEnabled(1);
		}
	}
}

void Race_GameTypeBillyHatchet::Init()
{
	m_pControlRacer = 0;
	if (m_pBall != 0)
	{
		return;
	}
	Ball* const ball = new (kBallAlignment) Ball();
	m_pBall = ball;
	ball->init();
	m_pBall->m_pMode = this;
}

// The mode reset: the base reset; the scores, "out" flags and message flags of the five racers
// cleared; mode time and capture delay zero; the counter panel to send again; the clock set to
// the difficulty's time limit (difficulties past 2 use the first event). Every arena object with
// a node is shown (node flag 1) with no respawn time left. The player's tilt (tilt or alternative
// control) and inverted flight are kept for the end of the mode, and the player's viewport told
// (0x89). The HUD overlay is created when missing and set up; the games start on the next update.

void Race_GameTypeBillyHatchet::Reset()
{
	Race_GameTypeBase::Reset();
	m_unknown1AA14 = -1;
	m_unknown1AA18 = -1;
	m_isActive = 0;
	for (int i = 0; i < 5; ++i)
	{
		m_scores[i] = 0;
		m_out[i] = 0;
		m_reviveTime[i][0] = 0.0f;
		m_reviveTime[i][1] = 0.0f;
		m_reviveTime[i][2] = 0.0f;
		m_reviveTime[i][3] = 0.0f;
		m_reviveTime[i][4] = 0.0f;
	}
	m_captureDelay = 0.0f;
	m_isActive = 1;
	m_modeTime = 0.0f;
	const int difficulty = g_GameConfig.m_aiDifficulty;
	const float timeLimit = static_cast<float>(m_events[difficulty >= 3 ? 0 : difficulty].m_timeLimit);
	m_openPanel = 1;
	for (int i = 0; i < m_numArenaObjects; ++i)
	{
		if (m_arenaObjects[i].GetNode().Get() != 0)
		{
			SeNodeBase* const node = m_arenaObjects[i].GetNode().Get();
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			m_objectRespawnTime[i] = 0.0f;
			m_objectShown[i] = 1;
		}
	}
	if (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0)
	{
		Racer* const player = RaceHandler::m_ppCar[0];
		if (player != 0)
		{
			if (player->m_view != Racer::kNoView)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_REVIVE_HIDE, player->m_view, 0, 0);
			}
			::User* const user = player->m_pUser;
			if (user != 0)
			{
				m_savedTiltOn = (user->m_controlOptions.m_tiltOn != 0 || user->m_controlOptions.m_altControl != UserControlOptions::kAltControl_Pad);
				m_savedInvertFlight = player->m_pUser->m_controlOptions.m_invertFlight == 1;
			}
			m_pControlRacer = player;
		}
	}
	m_clock = timeLimit;
	HUD::HUDOverlay::GetInstance()->Setup();
	m_startPending = 1;
}

// A player into the game; the first one also brings the ball in, at the car (which hides) or at
// the spawn point of the track when there is one.
void Race_GameTypeBillyHatchet::StartGame(int index)
{
	const bool first = index == 0;
	Racer* racer = RaceHandler::GetCar(index);
	if (racer != 0)
	{
		// the collision getter is called for the read and again for the write
		SlBody* const body = racer->m_models[::eVehicleType_Car].m_pBody;
		const unsigned int flags = body->GetAsPhysicsBody()->m_pShape->m_collisionFlags | CollisionTypes_Racer;
		racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = flags;
		racer->m_bumped = 0;
		VehicleScalingService* const scaling = static_cast<VehicleScalingService*>(racer->m_services.GetService(ServiceHash_VEHICLESCALINGSERVICE));
		if (scaling != 0)
		{
			scaling->CustomScaleModify(1.0f, 1.0f, 1.0f);
		}
		racer->m_stateMachine.ReqGoto(StateID_BehaviourGrid);
		racer->SetEnabled(1);
		RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
		if (marker != 0)
		{
			marker->Enable(0, 0xFFFFFFFF, 1);
		}
	}
	if (!first || m_pBall == 0)
	{
		return;
	}
	m_pBall->m_respotted = 1;
	m_pBall->m_size = kBallStartSize;
	m_pBall->m_wantedSize = kBallStartSize;
	SlSimdMath::SlVector4 position = g_SlVector4_ZeroPoint;
	racer = RaceHandler::GetCar(index);
	if (racer != 0)
	{
		position = racer->GetPhysPosition();
		VehicleModel* const model = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
		if (model != 0)
		{
			model->Disable(1, 1);
		}
	}
	const SeManagerBase* const manager = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
	if (manager != 0)
	{
		Se_TPointerArray<SeManagedNode > found;
		if (manager->FindInstancesByTag("Vehicle_spawn1", found) != 0 && found.GetSize() != 0)
		{
			const SePtr<SeInstanceTransformNode > node(static_cast<SeInstanceTransformNode*>(found[0]));
			position = node->m_world.row[3];
		}
	}
	m_pBall->Reset(position);
	SetupCamera(m_pBall->m_pCamera);
	m_pBall->m_pBody->SetBall(m_pBall->m_size * 0.5f);
}

void Race_GameTypeBillyHatchet::OnPostIntegrate(float dt)
{
	if (m_pBall == 0 || RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0)
	{
		return;
	}
	const Racer* const racer = RaceHandler::m_ppCar[0];
	if (racer == 0)
	{
		return;
	}
	const unsigned int index = racer->m_control;
	SlInputDevice* const device = SlInput::GetInputDevice(index);
	float y = 0.0f;
	float x = 0.0f;
	if (device != 0)
	{
		y = device->m_pPadChannels[device->GetCleanedFocusChannelRead(kBallChannel)].m_stickY;
		x = device->m_pPadChannels[device->GetCleanedFocusChannelRead(kBallChannel)].m_stickX;
	}
	if (x > -0.01f && x < 0.01f)
	{
		x = 0.0f;
	}
	if (y > -0.01f && y < 0.01f)
	{
		y = 0.0f;
	}
	m_pBall->Move(dt, x, y);
	m_pBall->UpdateCamera(dt);
}

// The ball's model under the scene root, at the ball's scale and without its own transform update.
void Ball::CreateEntities(Race_GameTypeBase*)
{
	using namespace SlSimdMath;
	SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_BillyHatchet_BallEntityPath).Get();
	if (definition == 0)
	{
		return;
	}
	SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
	if (root == 0)
	{
		return;
	}
	if (m_pNode.Get() != 0)
	{
		m_pNode->RemoveFromGraph(1);
		m_pNode = static_cast<SeInstanceTransformNode*>(0);
	}
	m_pNode = SePtr<SeInstanceTransformNode>(definition->Instance(0, root, 1));
	SeInstanceTransformNode* const node = m_pNode.Get();
	if (node == 0)
	{
		return;
	}
	node->m_bInheritTransforms = 0;
	const float scale = m_wantedSize * m_scale;
	// the scale matrix of (scale, scale, scale, 1) times the identity
	__declspec(align(16)) float size[4];
	SlVec(scale, scale, scale, 1.0f).Store(size);
	const SlMat matrix = Multiply(SlMat(SlVec(size[0], 0.0f, 0.0f, 0.0f), SlVec(0.0f, size[1], 0.0f, 0.0f), SlVec(0.0f, 0.0f, size[2], 0.0f), SlVec(0.0f, 0.0f, 0.0f, size[3])),
		SlMat(SlVec(cXAxis), SlVec(cYAxis), SlVec(cZAxis), SlVec(cWAxis)));
	matrix.Store(node->m_world);
	node->SignalDirty();
	matrix.Store(m_pNode.Get()->m_local);
	m_pNode.Get()->m_bLocalChanged = 1;
	m_pNode.Get()->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_pNode.Get()->m_initialMatrix, m_pNode.Get()->m_local);
	}
}

Race_GameTypeBillyHatchet::Race_GameTypeBillyHatchet()
{
	m_numArenaObjects = 0;
	m_pBall = 0;
	m_bananasCreated = 0;
	Race_GameTypeBillyHatchet::Init();
	m_introState = kIntroState_Start;
	m_urgent = 0;
	m_sortAscending = 0;
}

// A banana for each arena slot: the banana entity instanced under the scene root, the slot's old
// object destroyed, the new one made at the tagged node's position half a unit up, its model
// scaled by 1.25; then the ball's entities.
void Race_GameTypeBillyHatchet::CreateEntities(Se_TPointerArray<SeManagedNode >& nodes)
{
	SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_BillyHatchet_BananaEntityPath).Get();
	if (definition != 0)
	{
		SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
		if (root != 0)
		{
			for (int i = 0; i < m_numArenaObjects; ++i)
			{
				ArenaObject& arena = m_arenaObjects[i];
				const SePtr<SeInstanceEntityNode> entity(static_cast<SeInstanceEntityNode*>(definition->Instance(0, root, 1).Get()));
				if (entity.Get() == 0)
				{
					continue;
				}
				if (arena.GetNode().Get() != 0)
				{
					arena.Destroy();
				}
				SlSimdMath::SlVector4 position;
				SlSimdMath::SlVec(static_cast<SeInstanceTransformNode*>(nodes[i])->m_world.row[3]).Store(&position.X());
				position.Y() = position.Y() + 0.5f;
				arena.Create(this, entity, position, 0, ArenaObject::kType_Collect, 0);
				const float scale = 1.25f;
				const SlSimdMath::SlMat matrix(SlSimdMath::SlVec(scale, 0.0f, 0.0f, 0.0f), SlSimdMath::SlVec(0.0f, scale, 0.0f, 0.0f),
					SlSimdMath::SlVec(0.0f, 0.0f, scale, 0.0f), SlSimdMath::SlVec(SlSimdMath::cWAxis));
				const SePtr<SeNodeBase> object = arena.GetNode();
				SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(object.Get());
				node->SignalDirty();
				node->m_bLocalChanged = 1;
				SlSimdMath::Multiply(matrix, node->m_local).Store(node->m_local);
			}
		}
	}
	if (m_pBall != 0)
	{
		m_pBall->CreateEntities(this);
	}
}

// The base's enable, then once (when enabling): the arena slots for the "banana" tagged instances
// (at most 256), their entities and a reset. 0 when the base refuses.
int Race_GameTypeBillyHatchet::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0 && m_bananasCreated == 0)
	{
		m_bananasCreated = 1;
		Se_TPointerArray<SeManagedNode > found;
		m_numArenaObjects = 0;
		const SeManagerBase* const manager = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
		if (manager != 0)
		{
			char tag[0x10];
			sprintf_s(tag, sizeof(tag), "banana");
			if (manager->FindInstancesByTag(tag, found) != 0)
			{
				m_numArenaObjects = found.GetSize();
				if (static_cast<int>(found.GetSize()) > 0x100)
				{
					m_numArenaObjects = 0x100;
				}
			}
		}
		CreateEntities(found);
		Reset();
	}
	return 1;
}

void Race_GameTypeBillyHatchet::SetBallScale()
{
	int outCount = 0;
	for (int i = 0; i < 5; ++i)
	{
		if (m_out[i] != 0)
		{
			++outCount;
		}
	}
	if (outCount < 0)
	{
		outCount = 0;
	}
	else if (outCount > kMaxBallSizeIndex)
	{
		outCount = kMaxBallSizeIndex;
	}
	const int difficulty = g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty;
	const float size = m_events[difficulty].m_ballSizes[outCount];
	m_pBall->m_wantedSize = size;
	m_pBall->m_wantedRoll = m_pBall->m_baseRoll - m_pBall->m_wantedSize * 0.5f;
	m_pBall->m_wantedHeight = m_pBall->m_heightFactor * m_pBall->m_wantedSize;
	{
		const SlStringT<char> sound("Play_Ball_Grows");
		RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
	}
	Se_TPointerArray<SeGraphNode > streams;
	SeGraphNode* const model = m_pBall->m_pNode.Get();
	if (model != 0)
	{
		SeGraphNodeFindVisitor visitor = { &streams };
		model->VisitDecendantsThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI, visitor, 0);
	}
	for (unsigned int i = 0; i < streams.GetSize(); ++i)
	{
		const SePtr<SeInstanceAnimationStreamNode > stream(static_cast<SeInstanceAnimationStreamNode*>(streams[i]));
		if (i == kGrowStream)
		{
			stream->m_speed = 1.0f;
			stream->m_weight = 1.0f;
			stream->OnTrigger();
		}
		else
		{
			stream->m_playLooped = 0;
			stream->Stop();
			stream->m_weight = 0.0f;
		}
	}
	GameEffect* const effect = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_MB_ScaleUp_01);
	if (effect != 0)
	{
		effect->Reparent(m_pBall->m_pNode.Get());
		effect->Restart();
	}
}

void Race_GameTypeBillyHatchet::ResurrectRacer(unsigned int index)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(index));
	if (racer == 0)
	{
		return;
	}
	// the collision getter is called for the read and again for the write
	SlBody* const body = racer->m_models[::eVehicleType_Car].m_pBody;
	racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags =
		body->GetAsPhysicsBody()->m_pShape->m_collisionFlags | CollisionTypes_Racer;
	racer->m_stateMachine.ReqGoto(StateID_BehaviourHuman);
	racer->SetEnabled(1);
	VehicleScalingService* const scaling = static_cast<VehicleScalingService*>(racer->m_services.GetService(ServiceHash_VEHICLESCALINGSERVICE));
	if (scaling != 0)
	{
		scaling->CustomScaleModify(1.0f, 1.0f, 1.0f);
	}
	RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
	if (marker != 0)
	{
		marker->Enable(0, 0xFFFFFFFF, 1);
	}
	m_out[index] = 0;
	if (m_pBall == 0)
	{
		return;
	}
	for (unsigned int viewport = 0; viewport < kNumViewports; ++viewport)
	{
		const RacerInfo* const user = racer->m_pRacerInfo;
		m_reviveTime[index][viewport] = 0.0f;
		SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
		const char* const format = scenes->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("MB_REVIVED"));
		char text[0x80];
		sprintf_s(text, sizeof(text), format, user->m_pDisplayName);
		Race_GameTypeBase::ShowMessageText(text, kRevivedMessageTime, static_cast<int>(viewport), 0, 0, 1);
	}
	SetBallScale();
}

void Race_GameTypeBillyHatchet::CaptureRacer(unsigned int index)
{
	if (m_modeTime < m_captureDelay || m_out[index] != 0)
	{
		return;
	}
	const char* name = 0;
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(index));
	if (racer != 0)
	{
		const unsigned int flags = racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags & ~CollisionTypes_Racer;
		racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = flags;
		const RacerInfo* const user = racer->m_pRacerInfo;
		if (user != 0)
		{
			name = user->m_pDisplayName;
		}
		GenHashTable_AnimationHashes reaction;
		reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_FailedStunt);
		racer->RequestRacerReaction(reaction, 0.0f, 1);
		RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(racer, kVoice_Captured, kVoiceId_Captured, 0x80, 2000);
		for (int i = 0; i < 0x21; ++i)
		{
			if (g_BillyHatchet_CaptureShouts[i].m_character == racer->m_pRacerInfo->m_hash)
			{
				if (g_BillyHatchet_CaptureShouts[i].m_shout != 0)
				{
					Announcer::PlayAnnouncerShout(g_BillyHatchet_CaptureShouts[i].m_shout, 1, 0, 2000);
				}
				break;
			}
		}
		racer->m_statusController.SetStatus(::status_SpinOut, kStunTime);
		VehicleScalingService* const scaling = static_cast<VehicleScalingService*>(racer->m_services.GetService(ServiceHash_VEHICLESCALINGSERVICE));
		if (scaling != 0)
		{
			scaling->CustomScaleModify(1.0f, 0.5f, 1.0f);
		}
		RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
		if (marker != 0)
		{
			marker->Enable(1, 0xFFFFFFFF, 1);
			marker->SetTargetPosn(racer->GetPhysPosition(), 0);
			marker->SetTargetRacerID(static_cast<int>(index));
		}
		racer->SetEnabled(0);
		GameEffect* const effect = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_MB_Squash_01);
		if (effect != 0)
		{
			effect->Reparent(racer->GetNode().Get());
			effect->Restart();
		}
	}
	m_out[index] = 1;
	if (m_pBall != 0)
	{
		SetBallScale();
	}
	for (unsigned int table = 0; table < kNumTables; ++table)
	{
		m_reviveTime[table][index] = 0.0f;
	}
	int chasersLeft = 0;
	Racer* lastChaser = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (i != 0 && m_out[i] == 0)
		{
			++chasersLeft;
			lastChaser = RaceHandler::GetCar(i);
		}
	}
	if (name != 0)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			if (RaceHandler::GetCar(i) == 0)
			{
				continue;
			}
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			const char* const format = scenes->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("MB_CRUSHED"));
			char text[0x80];
			sprintf_s(text, sizeof(text), format, name);
			Race_GameTypeBase::ShowMessageText(text, kCrushedMessageTime, i, 0, 0, 1);
		}
	}
	if (chasersLeft == 1)
	{
		lastChaser->HandleScoringMessage(HASH_Score_MonkeyballLastmanstanding, 0, 1);
	}
}

void Ball::OnAddResult(const SlCollisionResultInfo& result)
{
	if ((result.m_pShapeA->m_collisionType & CollisionTypes_Racer) != 0 && (result.m_pShapeB->m_collisionType & CollisionTypes_Racer) != 0)
	{
		const SlBody* const bodyA = static_cast<const SlCollisionObject*>(result.m_pObjectA)->GetAsPhysicsBody();
		if (bodyA != 0)
		{
			const Racer* racer = RaceHandler::GetCarWithPhysicsBody(bodyA);
			if (racer == 0)
			{
				const SlBody* const bodyB = static_cast<const SlCollisionObject*>(result.m_pObjectB)->GetAsPhysicsBody();
				if (bodyB != 0)
				{
					racer = RaceHandler::GetCarWithPhysicsBody(bodyB);
				}
			}
			if (racer != 0)
			{
				for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
				{
					if (racer == RaceHandler::GetCar(i) && i != 0)
					{
						m_pMode->CaptureRacer(static_cast<unsigned int>(i));
						return;
					}
				}
			}
		}
	}
	if ((result.m_pShapeA->m_collisionType & CollisionTypes_World) != 0 || (result.m_pShapeB->m_collisionType & CollisionTypes_World) != 0)
	{
		return;
	}
	if ((result.m_pShapeA->m_collisionType & CollisionTypes_Trigger) == 0 && (result.m_pShapeB->m_collisionType & CollisionTypes_Trigger) == 0)
	{
		return;
	}
	const SlCollisionObject* const collider = (result.m_pShapeA->m_collisionType & CollisionTypes_Trigger) != 0 ? result.m_pObjectA : result.m_pObjectB;
	const SlCollisionListener* const owner = collider->m_pListener;
	const TriggerPhantomInstanceNode* const trigger = static_cast<const TriggerPhantomCollisionListener*>(owner)->m_pObject;
	for (unsigned int k = 0; k < kNumLinks; ++k)
	{
		if (trigger->m_messageHashes[k] == HASH_Respot)
		{
			SeInstanceTransformNode* const link = static_cast<SeInstanceTransformNode*>(trigger->m_links[k].Get());
			if (link != 0)
			{
				const SePtr<SeInstanceTransformNode> node(link);
				m_position = node->m_world.row[3];
				StartRespot();
			}
		}
	}
}

// ModeUpdate: the pending starts are made; the mode time runs (held one second past the capture
// delay). While the clock runs it counts down; at zero, or with no free racer left (the player
// scores the "all caught" message first), the game is over. Each picked banana counts down to its
// respawn and is shown again; each shown one spins (3 to 3.5 turns a second by its index) and a free
// racer within two metres picks it: a point, the banana hidden for the event's respawn time, the
// sound and the pickup effect on the racer; the target score ends the game. When the ball is in
// play every chaser's warning service is told whether the ball is near (flat distance) for the
// free ones; a free racer within five metres of the ball that is marked for capture is captured.
// A caught racer is revived by a free one staying within the revive range for the event's revive
// time (the HUD shows the revive start and end to both); the reviver scores the revive bonus.
void Race_GameTypeBillyHatchet::ModeUpdate(float dt)
{
	using namespace SlSimdMath;
	if (m_startPending != 0)
	{
		for (int i = 0; i < 5; ++i)
		{
			StartGame(i);
		}
		m_startPending = 0;
	}
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
	m_modeTime += dt;
	if (m_modeTime > m_captureDelay)
	{
		m_modeTime = m_captureDelay + 1.0f;
	}
	if (!(m_clock > 0.0f))
	{
		return;
	}
	m_clock -= dt;
	if (m_clock <= 0.0f)
	{
		SetGameOver();
		return;
	}
	const int active = RaceHandler::m_iNumActiveRacers;
	int free = 0;
	for (int i = 0; i < active; ++i)
	{
		if (i != 0 && m_out[i] == 0)
		{
			++free;
		}
	}
	if (free == 0)
	{
		Racer* const player = (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0) ? RaceHandler::m_ppCar[0] : 0;
		if (player != 0)
		{
			player->HandleScoringMessage(HASH_Score_EndingMonkeyballCaughtthemall, 0, 1);
		}
		SetGameOver();
		return;
	}

	for (unsigned int obj = 0; obj < static_cast<unsigned int>(m_numArenaObjects); ++obj)
	{
		ArenaObject& arena = m_arenaObjects[obj];
		if (m_objectShown[obj] == 0)
		{
			m_objectRespawnTime[obj] -= dt;
			if (m_objectRespawnTime[obj] <= 0.0f)
			{
				m_objectShown[obj] = 1;
				const SePtr<SeNodeBase> node = arena.GetNode();
				node.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			}
			continue;
		}
		if (arena.GetNode().Get() == 0)
		{
			continue;
		}
		SlMatrix4A spun;
		SlSimdMath::CopyMatrix(spun.AsMatrix4(), static_cast<SeInstanceTransformNode*>(arena.GetNode().Get())->m_world);
		SlMatrix4_PreRotateY(&spun.AsMatrix4(), (static_cast<float>(obj % 6) * 0.1f + 3.0f) * dt);
		{
			const SePtr<SeNodeBase> object = arena.GetNode();
			SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(object.Get());
			SlSimdMath::CopyMatrix(node->m_local, spun.AsMatrix4());
			node->m_bLocalChanged = 1;
			node->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
			}
		}
		for (int i = 0; i < 5; ++i)
		{
			if (i == 0 || m_out[i] != 0)
			{
				continue;
			}
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer == 0)
			{
				continue;
			}
			const SlVec position(racer->GetPhysPosition());
			const SlVec banana(static_cast<SeInstanceTransformNode*>(arena.GetNode().Get())->m_world.row[3]);
			const float distance = Sqrt(LengthSq3(banana - position)).X();
			if (distance < 2.0f)
			{
				m_objectShown[obj] = 0;
				++m_scores[i];
				{
					const SePtr<SeNodeBase> node = arena.GetNode();
					node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				}
				m_objectRespawnTime[obj] = m_events[(g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty)].m_bananaRespawn;
				{
					const SlStringT<char> sound("Play_Banana");
					RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
				}
				GameEffect* const effect = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_PICKUP_01);
				if (effect != 0)
				{
					effect->Reparent(racer->GetEntity(::eVehicleType_Current));
					effect->Restart();
				}
				if (m_scores[i] >= m_events[(g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty)].m_targetScore)
				{
					SetGameOver();
				}
				break;
			}
		}
	}

	SlVector4 ball;
	SlVec(g_SlVector4_Zero).Store(ball);
	if (m_pBall != 0)
	{
		ball = m_pBall->m_matrix.row[3];
	}
	if (m_isActive == 0)
	{
		return;
	}
	for (int i = 0; i < active; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (i == 0 || racer == 0)
		{
			continue;
		}
		WarningIndicatorService* const warning = static_cast<WarningIndicatorService*>(racer->m_services.GetService(ServiceHash_WARNINGINDICATOR));
		SlVector4 position;
		position = racer->GetPhysPosition();
		if (warning != 0)
		{
			SlVector4 flat;
			(SlVec(position) - SlVec(ball)).Store(flat);
			flat.Y() = 0.0f;
			const float distanceSq = LengthSq3(SlVec(flat)).X();
			if (distanceSq < m_events[(g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty)].m_warningDistanceSq && m_out[i] == 0)
			{
				warning->SetBlockingWarning(1, ball);
			}
			else
			{
				warning->SetBlockingWarning(0, ball);
			}
		}
		if (m_out[i] == 0)
		{
			const float distanceSq = LengthSq3(SlVec(position) - SlVec(ball)).X();
			if (distanceSq < 25.0 && racer->m_bumped != 0)
			{
				Racer* const player = RaceHandler::GetCar(0);
				if (player != 0)
				{
					player->HandleScoringMessage(HASH_Score_MonkeyballCrushed, 0, 1);
				}
				CaptureRacer(i);
			}
			continue;
		}
		int started = 0;
		int lost = 0;
		int near = 0;
		for (int j = 0; j < 5; ++j)
		{
			Racer* const other = RaceHandler::GetCar(j);
			if (other == 0 || i == j || j == 0 || m_out[j] != 0)
			{
				continue;
			}
			const float distanceSq = LengthSq3(SlVec(other->GetPhysPosition()) - SlVec(position)).X();
			float& time = m_reviveTime[i][j];
			if (distanceSq < 30.0)
			{
				if (time == 0.0f)
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_REVIVE_START, other->m_view, 0, 0);
					started = 1;
				}
				time += dt;
				near = 1;
				if (m_events[(g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty)].m_reviveTime <= time)
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_REVIVE_END, other->m_view, 0, 0);
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_REVIVE_END, racer->m_view, 0, 0);
					racer->SetEnabled(0);
					ResurrectRacer(i);
					other->HandleScoringMessage(HASH_Score_MonkeyballRestore, 0, 1);
					GenHashTable_AnimationHashes reaction;
					reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_SuccessfulStunt_Lvl_2);
					other->RequestRacerReaction(reaction, 0.0f, 1);
					RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(other, 0x47, 0x226, 0x80, 2000);
					m_scores[j] += m_events[(g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty)].m_reviveBonus;
					break;
				}
			}
			else if (time > 0.0f)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_REVIVE_END, other->m_view, 0, 0);
				time = 0.0f;
				lost = 1;
			}
		}
		if (near != 0)
		{
			if (started != 0)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_REVIVE_START, racer->m_view, 0, 0);
			}
		}
		else if (lost != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_REVIVE_END, racer->m_view, 0, 0);
		}
	}
	Racer* const player = (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0) ? RaceHandler::m_ppCar[0] : 0;
	if (player->m_bumped != 0)
	{
		player->m_bumped = 0;
	}
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		HUDUpdate(dt, 0);
	}
	UpdateNavigationMarkers();
}
