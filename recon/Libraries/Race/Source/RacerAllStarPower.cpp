#include "AllStarSetup.h"
#include "RacerAllStarPower.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"

#include "GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/GameEffectAllStar.h"
#include "Inventory.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionResponsePlane.h"
#include "RacerEffects.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "RacerStunt.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeRender/Common/SeCamera.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ServiceList.h"
#include "SlPhysics/Common/SlXML.h"
#include "User.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "World.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "SeCore/Common/SeNodeBase.inl"

#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SuMTRand.h"
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "GenHashTable_FruitMachineAwards.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "SeCore/Common/SePtrBase.h"

#include <new>
#include "Animator.h"
#include "MessageManager.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionListener.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponsePlaneHover.h"
#include "Libraries/Race/Source/RacingGame/RacerTransformService.h"
#include "Libraries/Race/Source/RacingGame/AllStarCoinManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeRender/Common/SeEntity.h"

#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeAnimation/Common/SeAnimationManager.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/HoverPlaneParams.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacerAllStarPower.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD { class MsgParam; }

namespace
{
	const unsigned int kSegmentCount = 14;

	const unsigned int kNumRacerSlots = 0x23;            // the per-racer records (the loop stops at this many)

	const unsigned int kNumSegmentBounds = 15;

	const unsigned int kSetup_NumRacerRecords = 0x23;

	const int kMaxPoints = 100;
	const unsigned int kShoutDelay = 2000;

	const unsigned int kBonus_DoubleAllStar = FM_LONGALLSTAR;
	const unsigned int kAward_DoubleAllStar = 14;      // the fruit machine award that doubles the duration
}

namespace AllStar
{
	void RacerAllStarPower::SetCurrentDriveMode(::eDriveMode mode)
	{
		const unsigned int requested = static_cast<unsigned int>(mode);
		if (requested == ::eDriveMode_Any)
		{
			return;
		}

		const unsigned int previous = m_driveMode;
		m_driveMode = requested;
		if (requested != previous && (requested == ::eDriveMode_Plane || previous == ::eDriveMode_Plane))
		{
			m_pOwner->UpdatePlaneSetup();
		}
		if (m_driveMode != ::eDriveMode_Plane && previous == ::eDriveMode_Plane)
		{
			m_pOwner->ResetNumberOfStunts();
		}
	}

	void RacerAllStarPower::SwitchState(AllStar::State state)
	{
		m_state = state;
		m_stateTime = 0.0f;
	}

	int RacerAllStarPower::CalcCurrentQuart(unsigned int segment)
	{
		if (m_pOwner == 0)
		{
			return -1;
		}
		return static_cast<int>(segment / 3);
	}

	unsigned int RacerAllStarPower::GetCurrentSegment()
	{
		if (m_pOwner != 0)
		{
			RacerStats* const stats = m_pOwner->m_pRacerStats;
			if (stats != 0)
			{
				const float distance = stats->GetCurrentTrackDistance(1);
				for (unsigned int i = 0; i < kSegmentCount; ++i)
				{
					if (m_segmentBounds[i] <= distance && distance < m_segmentBounds[i + 1])
					{
						return i;
					}
				}
			}
		}
		return 0xFFFFFFFF;
	}

	void RacerAllStarPower::InitialiseService()
	{
		if (m_valid == 0)
		{
			if (m_pOwner != 0)
			{
				const RacerEffects* const effects = static_cast<const RacerEffects*>(m_pOwner->m_services.GetService(ServiceHash_RACEREFFECTS));
				if (effects != 0)
				{
					m_pEffect = effects->m_pAllStar;
				}
				m_pInventory = static_cast<Inventory*>(m_pOwner->m_services.GetService(ServiceHash_INVENTORY));
			}

			m_valid = m_pOwner != 0 && m_pEffect != 0 && m_pInventory != 0;
		}

		m_duration = m_pSetup->m_allStarDuration;
		m_state = State_Init;
		m_runTime = 0.0f;
		m_autoDriving = 0;
		m_stateTime = 0.0f;
		m_animPlaying = 0;
		m_brakeSpeedLimit = 0.0f;
		m_planeWeaponGiven = 0;
		m_brakeStrength = 0.0f;
		m_unknown84 = 0;
		m_brakeTime = 0.0f;
		m_startRequested = 0;
		m_baseSpeed = 0.0f;
		m_musicStarted = 0;
		m_raceStarted = 0;
		m_lastQuarter = 0;
		m_introTopSpeed = 1.0f;
		m_pointsPending = 0;
		m_pointsNew = 0;
		m_stickerGiven = 0;
		m_previousDriveMode = ::eDriveMode_Any;
		m_driveMode = ::eDriveMode_Any;
		m_points = m_startPoints;
		m_lastSegment = 0xFFFFFFFF;
		m_numRacersAtStart = RaceHandler::m_iNumActiveRacers;
	}

	void AllStarSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "AllStarPower", flags, 1);
		if (group == 0)
		{
			return;
		}

		SlXML::AccessGap(group, "Misc", flags);
		SlXML::AccessF32(group, "allStarDuration", &m_allStarDuration, flags, -1.0f, 60.0f, 0.01f);
		SlXML::AccessF32(group, "triggerDuration", &m_triggerDuration, flags, 0.0f, 30.0f, 0.01f);
		SlXML::AccessF32(group, "introDuration", &m_introDuration, flags, 0.0f, 30.0f, 0.01f);
		SlXML::AccessF32(group, "outroDurationStage1", &m_outroDurationStage1, flags, 0.0f, 30.0f, 0.01f);
		SlXML::AccessF32(group, "outroDurationStage2", &m_outroDurationStage2, flags, 0.0f, 30.0f, 0.01f);
		SlXML::AccessBool(group, "enableTrackWallCollisions", &m_enableTrackWallCollisions, flags);
		SlXML::AccessBool(group, "useBoost", &m_useBoost, flags);
		SlXML::AccessBool(group, "useBoostCameraEffects", &m_useBoostCameraEffects, flags);
		SlXML::AccessBool(group, "useTrackOrientedEffects", &m_useTrackOrientedEffects, flags);
		SlXML::AccessBool(group, "forceTransformIntoPlane", &m_forceTransformIntoPlane, flags);

		SlXML::AccessGap(group, "TopSpeedMultipliers", flags);
		SlXML::AccessF32(group, "TopSpeedMul_Land", &m_topSpeedMulLand, flags, 0.0f, 2.0f, 0.01f);
		SlXML::AccessF32(group, "TopSpeedMul_Water", &m_topSpeedMulWater, flags, 0.0f, 2.0f, 0.01f);
		SlXML::AccessF32(group, "TopSpeedMul_Air", &m_topSpeedMulAir, flags, 0.0f, 2.0f, 0.01f);

		SlXML::AccessGap(group, "BrakingAssist", flags);
		SlXML::AccessF32(group, "brakingAssist", &m_brakingAssist, flags, 0.0f, 1.0f, 0.01f);
		SlXML::AccessF32(group, "brakingAssistLookAhead", &m_brakingAssistLookAhead, flags, 0.0f, 1000.0f, 1.0f);
		SlXML::AccessF32(group, "brakingAssistDuration", &m_brakingAssistDuration, flags, 0.0f, 10.0f, 0.1f);

		SlXML::AccessGap(group, "CornerSpeeds", flags);
		SlXML::AccessF32(group, "CornerSeverity_Low", &m_cornerSeverity[0], flags, 0.0f, 200.0f, 0.01f);
		SlXML::AccessF32(group, "CornerSeverity_Medium", &m_cornerSeverity[1], flags, 0.0f, 200.0f, 0.01f);
		SlXML::AccessF32(group, "CornerSeverity_High", &m_cornerSeverity[2], flags, 0.0f, 200.0f, 0.01f);

		SlXML::AccessGap(group, "Effects", flags);
		SlXML::AccessF32(group, "effectFadeInSpeed", &m_effectFadeInSpeed, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(group, "effectFadeOutSpeed", &m_effectFadeOutSpeed, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(group, "effectFadeOutSpeed", &m_effectFadeOutSpeed, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(group, "cameraEffectMinSpeed", &m_cameraEffectMinSpeed, flags, 0.0f, 200.0f, 0.01f);
		SlXML::AccessF32(group, "cameraEffectMaxSpeed", &m_cameraEffectMaxSpeed, flags, 0.0f, 200.0f, 0.01f);

		AllStar::AllStarRacerSetup* record = m_racers;
		for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
		{
			if (i >= kNumRacerSlots)
			{
				return;
			}

			const RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
			if (racer != 0 && racer->m_availableInFrontEnd)
			{
				SlXMLAttribute* const entry = SlXML::AccessAttribute(
					group, racer->m_pName, flags, 0);
				SlXML::AccessGap(entry, "TopSpeedMultiplier", flags);
				SlXML::AccessF32(entry, "TopSpeedMul", &record->m_topSpeedMul, flags, 0.0f, 2.0f, 0.01f);
				SlXML::AccessGap(entry, "ModelOffset", flags);
				SlXML::AccessVector(entry, "ModelOffset", &record->m_modelOffset, flags,
					-5.0f, 5.0f, 0.01f);
			}
			++record;
		}
	}

// the racer's viewport goes back to its own camera
	int RacerAllStarPower::StopCameraAnim()
	{
		if (m_animCreated == 0)
		{
			return 0;
		}
		const int viewport = static_cast<int>(m_pOwner->m_view);
		RaceHandler::m_pWorld->m_pCameraManager->SetMayaCameraForViewport(viewport, 0, m_pSetup->m_cameraBlend, 0, 0);
		RaceHandler::m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(static_cast<int>(m_pOwner->m_view));
		m_animPlaying = 0;
		return 1;
	}

// the top speed multiplier: the intro's, else the drive mode's times the racer's own
	float RacerAllStarPower::GetTopSpeedMul() const
	{
		float multiplier = 1.0f;
		if (m_valid == 0 || m_state <= State_Inactive)
		{
			return multiplier;
		}
		if (m_state == State_Intro)
		{
			return m_introTopSpeed;
		}
		switch (m_driveMode)
		{
		case ::eDriveMode_Car:
			multiplier = m_pSetup->m_topSpeedMulLand;
			break;
		case ::eDriveMode_Plane:
			multiplier = m_pSetup->m_topSpeedMulAir;
			break;
		case ::eDriveMode_Boat:
			multiplier = m_pSetup->m_topSpeedMulWater;
			break;
		}
		const unsigned int index = GameDatabase::GetRacerIndex(m_pOwner->m_pRacerInfo);
		if (index < kSetup_NumRacerRecords)
		{
			multiplier = m_pSetup->m_racers[index].m_topSpeedMul * multiplier;
		}
		return multiplier;
	}

	unsigned int RacerAllStarPower::CalcSegementPoints()
	{
		const Racer* const racer = m_pOwner;
		if (racer == 0)
		{
			return 0;
		}
		const RacerStats* const stats = racer->m_pRacerStats;
		if (stats == 0)
		{
			return 0;
		}
		const int points = stats->m_position - RaceHandler::m_iNumActiveRacers / 2 + 1;
		return points <= 0 ? 0 : static_cast<unsigned int>(points);
	}

// in a race: each new quarter of the race banks the pending points; each new segment (below 12)
// earns points for a racer in the back half
	void RacerAllStarPower::UpdateAwardAllStar(float)
	{
		if (RaceHandler::m_eRaceType != ::eRaceType_Race || m_raceStarted == 0)
		{
			return;
		}
		const int segment = static_cast<int>(GetCurrentSegment());
		if (segment >= 0)
		{
			const int quarter = CalcCurrentQuart(segment);
			if (quarter < 3 && m_lastQuarter < quarter)
			{
				m_pointsPending += m_pointsNew;
				m_points += m_pointsPending;
				m_pointsNew = 0;
				::User* const user = m_pOwner->m_pUser;
				if (user != 0)
				{
					user->m_allStarPoints = m_points;
				}
			}
			if (segment > m_lastSegment && segment < 12)
			{
				m_pointsNew += static_cast<int>(CalcSegementPoints());
			}
			m_lastQuarter = quarter;
			m_lastSegment = segment;
		}
		if (m_points > kMaxPoints)
		{
			m_points = kMaxPoints;
		}
	}

// the race is cut into 15 equal segments of the whole distance (track length times laps)
	void RacerAllStarPower::SetupAllStarSegments()
	{
		if (m_pOwner == 0 || Siff::NavData::Navigation::s_pNavigation == 0)
		{
			return;
		}
		const float total = Siff::NavData::Navigation::s_pNavigation->m_trackLength * static_cast<float>(RaceHandler::m_iNumLaps);
		const float length = total / 15.0f;
		float* bounds = m_segmentBounds;
		for (unsigned int i = 0; i < kNumSegmentBounds; ++i)
		{
			*bounds++ = static_cast<float>(i + 1) * length;
		}
	}

// the auto drive hands back after its time; the plane gets its all star weapon once; the power
// ends after its duration
	void RacerAllStarPower::UpdateState_Active(float dt)
	{
		if (m_pSetup->m_autoDrive != 0)
		{
			if (m_autoDriving != 0 && m_runTime > m_pSetup->m_autoDriveTime)
			{
				m_autoDriving = 0;
				m_pOwner->SwitchToHumanControl();
				m_pOwner->SetEnableDrift(1);
			}
					{
				RacerStunt* const stunt = static_cast<RacerStunt*>(m_pOwner->m_services.GetService(ServiceHash_RACERSTUNT));
				if (stunt != 0)
				{
					stunt->m_enabled = 1;
				}
			}
		}
		if (m_planeWeaponGiven == 0 && m_pOwner->m_driveMode == ::eDriveMode_Plane)
		{
			Inventory* const inventory = m_pInventory;
			inventory->m_hudEnabled = 1;
			inventory->AddWeapon(m_pOwner->m_pRacerInfo->m_allStarBaseWeaponType, 0, 0, 0, 0);
			m_planeWeaponGiven = 1;
		}
		UpdateAutoBraking(dt);
		if (m_duration != -1.0f && m_runTime > m_duration)
		{
			m_pOwner->StopAllStarPower(0);
		}
	}

// the camera animation's nodes show, the animation plays and the racer's viewport follows it
	int RacerAllStarPower::StartCameraAnim()
	{
		if (m_animCreated == 0)
		{
			return 0;
		}
		m_animScene->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
		m_animCamera->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
		SeInstanceAnimationStreamNode* const anim = m_anim;
		anim->m_weight = 1.0f;
		anim->OnTrigger();
		m_animPlaying = 1;
		RaceHandler::m_pWorld->m_pCameraManager->SetMayaCameraForViewport(static_cast<int>(m_pOwner->m_view), m_animCamera,
			m_pSetup->m_cameraBlend, 0, 0);
		return 1;
	}

	void RacerAllStarPower::ResetAfterStop()
	{
		if (m_pSetup->m_autoDrive != 0)
		{
					{
				RacerStunt* const stunt = static_cast<RacerStunt*>(m_pOwner->m_services.GetService(ServiceHash_RACERSTUNT));
				if (stunt != 0)
				{
					stunt->m_enabled = 1;
				}
			}
		}
		m_duration = m_pSetup->m_allStarDuration;
		m_autoDriving = 0;
		m_animPlaying = 0;
		m_runTime = 0.0f;
		m_planeWeaponGiven = 0;
		m_stateTime = 0.0f;
		m_unknown84 = 0;
		m_brakeSpeedLimit = 0.0f;
		m_startRequested = 0;
		m_brakeStrength = 0.0f;
		m_musicStarted = 0;
		m_brakeTime = 0.0f;
		m_baseSpeed = 0.0f;
		m_previousDriveMode = ::eDriveMode_Any;
		m_driveMode = ::eDriveMode_Any;
		m_introTopSpeed = 1.0f;
		m_state = State_Inactive;
	}

	int RacerAllStarPower::CheckAwardAllStar(float chance)
	{
		const Racer* const racer = m_pOwner;
		if (racer != 0)
		{
			const RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0)
			{
				const unsigned int place = static_cast<unsigned int>(stats->m_position);
				if (place == 0)
				{
					return 0;
				}
				if (Network_IsNetworkGame() && place < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers / 2))
				{
					return 0;
				}
			}
		}
		int eligible = 0;
		if (m_lastSegment > 2 && m_lastSegment < 13)
		{
			eligible = 1;
		}
		const int scaled = static_cast<int>(static_cast<unsigned int>(static_cast<float>(m_points) * chance));
		unsigned int percent;
		if (scaled < 0)
		{
			percent = 0;
		}
		else
		{
			percent = scaled > kMaxPoints ? kMaxPoints : static_cast<unsigned int>(scaled);
		}
		if (eligible == 0)
		{
			return 0;
		}
		unsigned int value = RandGame.genrand_u32();
		if (static_cast<unsigned int>(static_cast<unsigned char>(value) % 100) >= percent)
		{
			return 0;
		}
		m_startPoints = 0;
		m_pointsNew = 0;
		m_pointsPending = 0;
		m_points = 0;
		::User* const user = m_pOwner->m_pUser;
		if (user != 0)
		{
			user->m_allStarPoints = 0;
		}
		return 1;
	}

// the race starts with 90% of the given points
	void RacerAllStarPower::StartRace(unsigned int points)
	{
		m_raceStarted = 1;
		const int start = static_cast<int>(static_cast<unsigned int>(static_cast<float>(points) * 0.9f));
		m_points = start;
		m_startPoints = start;
		SetupAllStarSegments();
	}

// after the second outro stage's auto drive the racer drives again; after its time the effects
// stop and the power resets
	void RacerAllStarPower::UpdateState_OutroStage2(float)
	{
		if (m_pSetup->m_autoDrive != 0 && m_autoDriving != 0 &&
			m_stateTime >= m_pSetup->m_outroAutoDriveTime)
		{
			m_pOwner->SwitchToHumanControl();
			m_pOwner->SetEnableDrift(1);
			m_autoDriving = 0;
		}
		if (m_stateTime >= m_pSetup->m_outroDurationStage2)
		{
			m_pEffect->StopAllEffects(1);
			ResetAfterStop();
		}
	}

// the power ends: effects, the all star weapon and context go; at once (or with the exit
// effect and the outro)
	void RacerAllStarPower::Stop(unsigned int immediately)
	{
		if (m_valid == 0)
		{
			return;
		}
		m_pEffect->StopCameraEffect(1);
		m_pEffect->StopVehicleEffect();
		m_pEffect->StopTransformEffect();
		m_pInventory->RemoveWeapon(0);
		m_pInventory->m_hudEnabled = 1;
		switch (m_driveMode)
		{
		case ::eDriveMode_Car:
			m_pInventory->SetActiveContext(::inventory_context_Car);
			break;
		case ::eDriveMode_Plane:
			m_pInventory->SetActiveContext(::inventory_context_Plane);
			break;
		case ::eDriveMode_Boat:
			m_pInventory->SetActiveContext(::inventory_context_Boat);
			break;
		}
		if (m_animPlaying != 0)
		{
			StopCameraAnim();
		}
		if (immediately != 0)
		{
			StopAllStarSounds(1);
			ExitAllStarDriveMode(1);
			m_pEffect->StopAllEffects(0);
			ResetAfterStop();
			return;
		}
		m_pEffect->PlayExitEffect();
		if (m_pOwner->m_isAlternateVersion != 0)
		{
			RacerEffects* const effects = static_cast<RacerEffects*>(m_pOwner->m_services.GetService(ServiceHash_RACEREFFECTS));
			if (effects != 0)
			{
				effects->StartTransformEffect(::eDriveMode_Plane, static_cast<::eDriveMode>(m_driveMode));
			}
		}
		StopAllStarSounds(0);
		SwitchState(State_OutroStage1);
	}

// a racer that is not finished or already powered gets the all star weapon (and the HUD and the
// announcer say so)
	void RacerAllStarPower::Enable()
	{
		if (RaceHandler::GetIsFinished(m_pOwner->m_index) != 0 ||
			(m_pOwner->m_statusController.m_activeStatusMask & ::status_AllStar) != 0)
		{
			return;
		}
		if (m_pInventory->GetWeaponInSlot(0) == ::kWPN_ALLSTAR)
		{
			return;
		}
		const int viewport = static_cast<int>(m_pOwner->m_view);
		if (viewport >= 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_STAR_BAR_ENABLE,
				static_cast<unsigned int>(viewport), 0, 0);
		}
		m_pInventory->SetActiveContext(::inventory_context_AllStar);
		m_pInventory->RemoveWeapon(0);
		m_pInventory->AddWeapon(::kWPN_ALLSTAR, 0, 0, 0, 0);
		if ((m_pOwner->m_control != EControlType_AI && m_pOwner->m_control != EControlType_RemoteAI && m_pOwner->m_control != EControlType_Remote))
		{
			Announcer::PlayAnnouncerShout(HASH_AllStar, 1, 0, kShoutDelay);
		}
	}

	void RacerAllStarPower::OnGameStop()
	{
		if (m_valid != 0 && (m_pOwner->m_statusController.m_activeStatusMask & ::status_AllStar) != 0)
		{
			Stop(1);
		}
	}

// the camera animation is made (when the racer has a viewport); then the power waits
	void RacerAllStarPower::UpdateState_Init(float)
	{
		if (m_pOwner->m_view != Racer::kNoView && m_animCreated == 0)
		{
			m_animCreated = CreateCameraAnim();
		}
		m_sound = 0;
		SwitchState(State_Inactive);
	}

// a requested start is sent to every peer
	void RacerAllStarPower::UpdateState_Inactive(float)
	{
		if (m_startRequested != 0)
		{
			m_pOwner->SendNetMessage_StartAllStar();
			m_startRequested = 0;
		}
		m_musicStarted = 0;
	}

	void RacerAllStarPower::UpdateService(float dt)
	{
		if (m_valid == 0)
		{
			return;
		}
		UpdateAwardAllStar(dt);
		if (m_state > State_Inactive)
		{
			m_runTime = dt + m_runTime;
			m_stateTime = m_stateTime + dt;
		}
		switch (m_state)
		{
		case State_Init:
			UpdateState_Init(dt);
			return;
		case State_Inactive:
			UpdateState_Inactive(dt);
			return;
		case State_InitTrigger:
			UpdateState_InitTrigger(dt);
			return;
		case State_Trigger:
			UpdateState_Trigger(dt);
			return;
		case State_Intro:
			UpdateState_Intro(dt);
			return;
		case State_Active:
			UpdateState_Active(dt);
			return;
		case State_OutroStage1:
			UpdateState_OutroStage1(dt);
			return;
		case State_OutroStage2:
			UpdateState_OutroStage2(dt);
			return;
		}
	}

// an enabled power waiting to start (state 1) moves to state 2 with its timer cleared
	void RacerAllStarPower::Start()
	{
		if (m_valid != 0 && m_state == State_Inactive)
		{
			SwitchState(State_InitTrigger);
		}
	}

// The model offset in all-star mode (past the intro, state 4 on): the racer's character offset
// (the setup's table, 0x20 bytes per racer, 35 racers) composed onto the model matrix as a
// translation (the identity matrix with the offset added to its last row). The auto
// braking: braking markers (type 0x34, levels 0..2) ahead on the racing line (the setup's
// lookahead) set a speed limit (mph; the setup's table), a brake strength
// (the setup's value) and a time (the setup's value); above the limit the
// racer brakes; with no time left the limit follows the racer's top speed.
	void RacerAllStarPower::ApplyModelOffset(SlSimdMath::SlMatrix4& matrix) const
	{
		if (m_valid == 0 || m_state < State_Intro)
		{
			return;
		}
		const unsigned int index = GameDatabase::GetRacerIndex(m_pOwner->m_pRacerInfo);
		if (index >= 0x23)
		{
			return;
		}
		using namespace SlSimdMath;
		const SlMatrix4& identity = g_SlMatrix4_Identity;
		const SlMat translate(SlVec(identity.row[0]), SlVec(identity.row[1]), SlVec(identity.row[2]),
			SlVec(m_pSetup->m_racers[index].m_modelOffset) + SlVec(identity.row[3]));
		Multiply(translate, matrix).Store(matrix);
	}

	void RacerAllStarPower::UpdateAutoBraking(float dt)
	{
		const AllStar::AllStarSetup* const setup = m_pSetup;
		Racer* const racer = m_pOwner;
		if (setup->m_brakingAssist == 0.0f)
		{
			return;
		}
		if (Siff::NavData::Navigation::s_pNavigation != 0 && racer != 0)
		{
			NavRacingLineLocation location;
			float travelled;
			racer->m_lineTracker.GetPointDownRacingLine(setup->m_brakingAssistLookAhead, &location, &travelled, 0, 0);
			const Siff::NavData::NavWaypointLink* const link = location.m_pLink;
			const Siff::NavData::NavWaypoint* const waypoint = link != 0 ? link->m_pFrom : 0;
			if (waypoint != 0)
			{
				for (unsigned int i = 0; i < waypoint->m_trackMarkerCount; ++i)
				{
					const Siff::NavData::NavTrackMarker* const marker = waypoint->m_pTrackMarkers[i];
					if (marker != 0 && marker->m_type == Siff::NavData::NavTrackMarker::eType_Braking && marker->m_nodeUid < 3)
					{
						m_brakeSpeedLimit = setup->m_cornerSeverity[marker->m_nodeUid];
						m_brakeStrength = setup->m_brakingAssist;
						m_brakeTime = setup->m_brakingAssistDuration;
						break;
					}
				}
			}
		}
		if (!(m_brakeTime > 0.0f))
		{
			m_brakeSpeedLimit = racer->m_topSpeedMph * 0.44707575f * 2.2367573f;
			return;
		}
		if (racer->GetVehicleSpeedMps() * 2.2367573f > m_brakeSpeedLimit)
		{
			racer->m_brakeScale = m_brakeStrength;
		}
		m_brakeTime = m_brakeTime - dt;
		if (m_brakeTime < 0.0f)
		{
			m_brakeStrength = 0.0f;
			m_brakeTime = 0.0f;
		}
	}

// The trigger and intro states and the closing sounds. Human racers (not the AI kinds 7..9, by the racer's kind)
// get the all-star mix and sounds; the PC's listener lookup is a shared stub that returns 0 (on the world audio manager
// with the player and 3).
	void RacerAllStarPower::UpdateState_InitTrigger(float)
	{
		m_pOwner->m_statusController.SetStatus(::status_AllStar, kStatusForever);
		if (m_duration != -1.0f)
		{
			const float duration = m_pSetup->m_allStarDuration;
			m_duration = duration;
			if (static_cast<unsigned int>(m_pOwner->m_pRacerStats->m_fruitItem) == kBonus_DoubleAllStar)
			{
				m_duration = duration * GameDatabase::m_pFruitMachineAwardsInfo[kAward_DoubleAllStar].m_value;
			}
		}
		m_pEffect->Start(0.0f);
		m_pEffect->PlayTriggerEffect();
		const unsigned int mode = static_cast<unsigned int>(m_pOwner->m_driveMode);
		m_driveMode = mode;
		m_previousDriveMode = mode;
		m_pInventory->SetActiveContext(::inventory_context_AllStar);
		m_pInventory->RemoveWeapon(0);
		m_pInventory->m_hudEnabled = 0;
		if (static_cast<int>(m_pOwner->m_view) >= 0)
		{
			float duration = m_duration;
			RaceHandler::m_pWorld->m_pHUDManager
				->HandleMessage(HUD::HUD_MSG_STAR_BAR_ACTIVATE, m_pOwner->m_view, reinterpret_cast<const  HUD::MsgParam*>(&duration), 1);
		}
		if ((m_pOwner->m_control != EControlType_AI && m_pOwner->m_control != EControlType_RemoteAI && m_pOwner->m_control != EControlType_Remote) && RaceHandler::GetIsFinished(m_pOwner->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_All_Star);
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlAudio_Wwise::GetIDFromString("Play_AS_Activate"), 0, RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(static_cast<EControlTypes>(m_pOwner->m_control), 3));
		}
		if (m_stickerGiven == 0 && (m_pOwner->m_control != EControlType_AI && m_pOwner->m_control != EControlType_RemoteAI && m_pOwner->m_control != EControlType_Remote))
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pOwner->m_pUser, "Racing Transformed", 1, 0);
			m_stickerGiven = 1;
		}
		SwitchState(State_Trigger);
	}

	void RacerAllStarPower::UpdateState_Intro(float)
	{
		const float intro = m_pSetup->m_introDuration;
		if (!(m_stateTime >= intro))
		{
			return;
		}
		if (m_animPlaying != 0)
		{
			if (m_anim->m_playing == 0)
			{
				StopCameraAnim();
			}
			if (m_animPlaying != 0)
			{
				return;
			}
		}
		m_pEffect->SetCameraEffectSpeedRange(m_pSetup->m_cameraEffectMinSpeed, m_pSetup->m_cameraEffectMaxSpeed);
		m_pEffect->StartCameraEffect();
		m_pEffect->PlayVehicleEffect();
		Racer* const racer = m_pOwner;
		if ((racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote))
		{
			const unsigned int listener = RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(static_cast<EControlTypes>(racer->m_control), 3);
			GameAudioManager* const audio = RaceHandler::m_pWorld->m_pAudioManager;
			audio->Play2DSound(SlAudio_Wwise::GetIDFromString("Play_AS_speed"), 0, listener);
		}
		SwitchState(State_Active);
	}

	void RacerAllStarPower::StopAllStarSounds(unsigned int quiet)
	{
		const int control = m_pOwner->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			return;
		}
		const unsigned int listener = RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(
			static_cast<EControlTypes>(control), 3);
		if (RaceHandler::GetIsFinished(m_pOwner->m_index) == 0)
		{
			if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse > 1)
			{
				RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_SplitScreen);
			}
			else
			{
				RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_Normal_DEFAULT);
			}
			if (quiet == 0 && !SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Is2DSoundPlaying(m_sound, listener))
			{
				GameAudioManager* const audio = RaceHandler::m_pWorld->m_pAudioManager;
				m_sound = audio->Play2DSound(SlAudio_Wwise::GetIDFromString("Play_AS_End"), 0, listener);
			}
		}
		GameAudioManager* const audio = RaceHandler::m_pWorld->m_pAudioManager;
		audio->Play2DSound(SlAudio_Wwise::GetIDFromString("Stop_AS_speed"), 0, listener);
	}
}   // namespace AllStar

__declspec(align(16)) AllStar::AllStarSetup AllStar::AllStarSetup::m_defaultSetup;      // 0x00BCFA70

// The setup's defaults: 10 s of all star, 0.7 s trigger, no intro or auto drive, outro 0.3 s +
// 2 s, camera blend 60, effect fade in 0.5 / out 1, track wall collisions on, boost off, full
// braking assist for 1 s, corner speeds 130 / 120 / 110, camera effect speeds 80..150, top speed
// multipliers 0.9 (car, boat) and 1.3 (plane), every racer's model offset zero and multiplier 1.
// Assumed: the members only this constructor writes (the two four-float values (0, 0, 0, 1) and
// (all 0), and the values 90 and 240) keep placeholder names.
namespace AllStar
{
	AllStarSetup::AllStarSetup()
	{
		m_unknown0 = 0;
		m_unknown4 = 0;
		m_allStarDuration = 10.0f;
		m_triggerDuration = 0.7f;
		m_introDuration = 0.0f;
		m_autoDriveTime = 0.0f;
		m_outroDurationStage1 = 0.3f;
		m_outroDurationStage2 = 2.0f;
		m_outroAutoDriveTime = 0.0f;
		m_unknown24 = 1.0f;
		m_cameraBlend = 60.0f;
		m_unknown2C = 0;
		m_unknown30 = SlColourfRGBA(0.0f, 0.0f, 0.0f, 1.0f);
		m_unknown40 = SlColourfRGBA(0.0f, 0.0f, 0.0f, 0.0f);
		m_effectFadeInSpeed = 0.5f;
		m_effectFadeOutSpeed = 1.0f;
		m_enableTrackWallCollisions = 1;
		m_useBoost = 0;
		m_useBoostCameraEffects = 0;
		m_brakingAssist = 1.0f;
		m_brakingAssistLookAhead = 0.0f;
		m_brakingAssistDuration = 1.0f;
		m_cornerSeverity[0] = 130.0f;
		m_cornerSeverity[1] = 120.0f;
		m_cornerSeverity[2] = 110.0f;
		m_useTrackOrientedEffects = 0;
		m_forceTransformIntoPlane = 0;
		m_autoDrive = 0;
		m_cameraEffectMinSpeed = 80.0f;
		m_cameraEffectMaxSpeed = 150.0f;
		m_unknown90 = 90.0f;
		m_unknown94 = 240.0f;
		m_topSpeedMulLand = 0.9f;
		m_topSpeedMulWater = 0.9f;
		m_topSpeedMulAir = 1.3f;
	}

// Construction and destruction. The setup is the shared all-star setup; the state
// starts at 0 with the drive modes unset (3), no duration override, and the fourteen segment
// bounds at -1. The destructor takes the camera animation node out of the
// graph and drops the four node references.
// the static initializer of the shared setup: its constructor over the image data

	RacerAllStarPower::RacerAllStarPower()
	{
		m_pOwner = 0;
		m_valid = 0;
		m_pSetup = &AllStar::AllStarSetup::m_defaultSetup;
		m_animCreated = 0;
		m_pEffect = 0;
		m_pInventory = 0;
		m_stickerGiven = 0;
		m_numRacersAtStart = 0;
		m_unknown94 = 0;
		m_startPoints = 0;
		m_sound = 0;
		m_duration = m_pSetup->m_allStarDuration;
		m_state = State_Init;
		m_autoDriving = 0;
		m_runTime = 0.0f;
		m_animPlaying = 0;
		m_stateTime = 0.0f;
		m_planeWeaponGiven = 0;
		m_brakeSpeedLimit = 0.0f;
		m_unknown84 = 0;
		m_brakeStrength = 0.0f;
		m_startRequested = 0;
		m_brakeTime = 0.0f;
		m_musicStarted = 0;
		m_baseSpeed = 0.0f;
		m_raceStarted = 0;
		m_points = 0;
		m_lastQuarter = 0;
		m_introTopSpeed = 1.0f;
		m_pointsPending = 0;
		m_pointsNew = 0;
		m_lastSegment = -1;
		m_previousDriveMode = ::eDriveMode_Any;
		m_driveMode = ::eDriveMode_Any;
		for (unsigned int i = 0; i < sizeof(m_segmentBounds) / sizeof(m_segmentBounds[0]); ++i)
		{
			m_segmentBounds[i] = -1.0f;
		}
	}

	RacerAllStarPower::~RacerAllStarPower()
	{
		if (m_animScene != 0)
		{
			m_animScene->RemoveFromGraph(1);
		}
	}

	void RacerAllStarPower::UpdateState_Trigger(float)
	{
		if (!(m_stateTime >= m_pSetup->m_triggerDuration))
		{
			return;
		}
		m_baseSpeed = m_pOwner->m_topSpeed * 0.44707575f;
		RacerCollisionResponsePlane* const plane = m_pOwner->GetVehicleModel(::eVehicleType_Plane)->m_pListener->GetPlaneResponse();
		if (plane != 0)
		{
			plane->m_hover.InitialiseForUse(*m_pOwner->GetTrackUp());
		}
		if (m_pSetup->m_forceTransformIntoPlane != 0)
		{
			RacerTransformService* const transforms = static_cast<RacerTransformService*>(m_pOwner->m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE));
			if (transforms != 0)
			{
				transforms->ClearQueuedTransforms();
			}
			Animator* const animator = m_pOwner->m_models[3].m_pAnimator;
			if (animator != 0)
			{
				animator->Reset();
			}
			m_pOwner->ForceVehicleTransform(::eDriveMode_Plane, 0);
		}
		else
		{
			::MessageManager::Send(MSG_TRANSFORM_PLANE, 0, m_pOwner, 0, 1);
		}
		m_pEffect->PlayTransformEffect();
		m_pOwner->UpdatePlaneSetup();
		m_pOwner->SetIsAlternateVersion(1, 0);
		if (m_pSetup->m_autoDrive != 0)
		{
			if ((m_pOwner->m_control != EControlType_AI && m_pOwner->m_control != EControlType_RemoteAI && m_pOwner->m_control != EControlType_Remote) && m_pOwner->IsInPreRaceState() == 0)
			{
				m_autoDriving = 1;
				m_pOwner->SwitchToAIControl();
				m_pOwner->SetEnableDrift(0);
			}
						{
				RacerStunt* const stunt = static_cast<RacerStunt*>(m_pOwner->m_services.GetService(ServiceHash_RACERSTUNT));
				if (stunt != 0)
				{
					stunt->m_enabled = 0;
				}
			}
		}
		if (m_animCreated != 0)
		{
			StartCameraAnim();
		}
		if (m_musicStarted == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->RequestAllStarMusicStart(m_pOwner);
			m_musicStarted = 1;
		}
		SwitchState(State_Intro);
	}

	void RacerAllStarPower::UpdateState_OutroStage1(float)
	{
		const AllStar::AllStarSetup* const setup = m_pSetup;
		if (!(m_stateTime >= setup->m_outroDurationStage1))
		{
			return;
		}
		Racer* const racer = m_pOwner;
		if (m_driveMode != ::eDriveMode_Plane && setup->m_autoDrive != 0 && setup->m_outroAutoDriveTime > 0.0f &&
			racer->IsHumanControlled() &&
			racer->IsInPreRaceState() == 0)
		{
			m_autoDriving = 1;
			racer->SwitchToAIControl();
			racer->SetEnableDrift(0);
		}
		if (m_pSetup->m_autoDrive != 0)
		{
						{
				RacerStunt* const stunt = static_cast<RacerStunt*>(racer->m_services.GetService(ServiceHash_RACERSTUNT));
				if (stunt != 0)
				{
					stunt->m_enabled = 0;
				}
			}
		}
		ExitAllStarDriveMode(0);
		SwitchState(State_OutroStage2);
	}

	void RacerAllStarPower::ExitAllStarDriveMode(unsigned int immediate)
	{
		if (m_pOwner->m_isAlternateVersion == 0 && immediate == 0)
		{
			switch (m_driveMode)
			{
			case ::eDriveMode_Car:
				if (m_pOwner->GetRacerTransformService() != 0)
				{
					m_pOwner->GetRacerTransformService()->StartVehicleTransform(::eDriveMode_Car, 1, 0);
				}
				break;
			case ::eDriveMode_Boat:
				if (m_pOwner->GetRacerTransformService() != 0)
				{
					m_pOwner->GetRacerTransformService()->StartVehicleTransform(::eDriveMode_Boat, 1, 0);
				}
				break;
			}
		}
		else
		{
			const unsigned int previous = m_driveMode;
			RacerTransformService* const transforms = static_cast<RacerTransformService*>(m_pOwner->m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE));
			if (transforms != 0)
			{
				transforms->ClearQueuedTransforms();
			}
			Animator* const animator = m_pOwner->m_models[3].m_pAnimator;
			if (animator != 0)
			{
				animator->Reset();
			}
			m_pOwner->ForceVehicleTransform(static_cast<::eDriveMode>(previous), 0);
			m_pOwner->SetIsAlternateVersion(0, 0);
		}
		m_pOwner->m_statusController.ClearStatus(::status_AllStar);
		const int hudIndex = static_cast<int>(m_pOwner->m_view);
		if (hudIndex >= 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_STAR_BAR_DEACTIVATE, static_cast<unsigned int>(hudIndex), 0, 0);
		}
		RaceHandler::m_pWorld->m_pAudioManager->RequestAllStarMusicStop(m_pOwner);
	}

// The "AllStar" attribute (made when missing) holds the all star setup, the shared hover plane
// parameters and the coin manager's setup.
	void SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
	{
		SlXMLAttribute* const attribute = SlXML::AccessAttribute(parent, "AllStar", flags, 1);
		if (attribute == 0)
		{
			return;
		}
		AllStarSetup::m_defaultSetup.Serialise(attribute, flags);
		HoverPlaneParams_SerialiseShared(attribute, flags);
		AllStarCoinManager::Serialise(attribute, flags);
	}

// The all-star camera of the owner's character (a racer with a viewport): the camera model is
// instanced on the racer's node, its animator gets the camera animation, and the camera node and
// the animation stream below the model are kept. 1 once all are there; 0 (with a debug print
// for a missing camera or animation definition) otherwise.
	int RacerAllStarPower::CreateCameraAnim()
	{
		if (m_valid == 0 || static_cast<int>(m_pOwner->m_view) < 0)
		{
			return 0;
		}
		const SePtr<SeDefinitionEntityNode > model(SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(m_pOwner->m_pRacerInfo->m_allStarCameraHash));
		if (model.Get() == 0)
		{
			SlDebugPrintfNoLevel("Failed to find all star camera definition for character \"%s\"\n", m_pOwner->m_pRacerInfo->m_pName);
			return 0;
		}
		m_animScene = model.Get()->Instance("AllStarCamera", m_pOwner->GetNode().Get(), 1);
		if (m_animScene.Get() != 0)
		{
			m_animAnimator = SePtr<SeInstanceAnimatorNode >(m_animScene->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI));
			if (m_animAnimator.Get() != 0)
			{
				const SePtr<SeDefinitionAnimationStreamNode > anim(
					SeAnimationManager::ms_pSE_RTTI_SINGLETON->FindDefinition(m_pOwner->m_pRacerInfo->m_allStarCameraAnimHash));
				if (anim.Get() == 0)
				{
					SlDebugPrintfNoLevel("Failed to find all star camera animation definition for character \"%s\"\n", m_pOwner->m_pRacerInfo->m_pName);
				}
				else
				{
					anim.Get()->Instance(0, m_animAnimator.Get(), 1);
					Se_TPointerArray<SeGraphNode > cameras;
					SeGraphNodeFindVisitor visitor = { &cameras };
					m_animScene->VisitDecendantsThatDeriveFrom(SeInstanceCameraNode::m_SE_RTTI, visitor, m_animScene->m_pFirstChild.Get());
					if (cameras.GetSize() == 0)
					{
						return 0;
					}
					m_animCamera = static_cast<SeInstanceCameraNode*>(cameras[0]);
					if (m_animCamera.Get() == 0)
					{
						return 0;
					}
					m_anim = SePtr<SeInstanceAnimationStreamNode >(
						m_animScene->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI));
					if (m_anim.Get() == 0)
					{
						return 0;
					}
					return 1;
				}
			}
		}
		return 0;
	}

	void RacerAllStarPower::SetServiceObject(void* object)
	{
		m_pOwner = static_cast<Racer*>(object);
	}
}
