#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionListener.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerSlowdownService.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "ServiceList.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "WeaponEffect_Flippy.h"
#include "WeaponEffect_UFO.h"
#include "WeaponSetup_Rocket.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "GenHashTable_FruitMachineAwards.h"
#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "WeaponSetupManager.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "World.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SePtr.h"
#include "GameEffect.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// an int in the original (its caller tests the whole of EAX)
int RacerSlowdownService::IsSlowing() const
{
	return m_activeSeverity != -1 || m_surfaceKind != -1;
}

void WeaponEffect_Flippy::EffectEnabled()
{
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	m_driveModeAtHit = racer->m_driveMode;
	m_triggerHit = 0;
	WeaponEffect_Base::EffectEnabled();

	// when this hit is the racer's worst current slowdown it lasts 60 units
	RacerSlowdownService* const slowdown = static_cast<RacerSlowdownService*>(racer->m_services.GetService(ServiceHash_RACERSLOWDOWNSERVICE));
	if (slowdown != 0)
	{
		int severity = slowdown->m_activeSeverity;
		if (severity != -1 || slowdown->m_surfaceKind != -1)
		{
			if (severity <= slowdown->m_surfaceKind)
			{
				severity = slowdown->m_surfaceKind;
			}
			if (severity == m_severity)
			{
				slowdown->m_timeLeft = 60.0f;
			}
		}
	}
}

void WeaponEffect_Flippy::Reset()
{
	WeaponEffect_Base::Reset();
	m_phase = kPhase_Start;
	m_flipping = 0;
	m_landed = 0;
	m_pFlipParticles = 0;
	m_pTransitionParticles = 0;
	m_pStatusParticles = 0;
}

float WeaponEffect_Flippy::GetTotalTime() const
{
	return m_pSetup->m_flippyTransitionInHoldTime + m_pSetup->m_flippyTransitionInLiftTime + m_pSetup->m_flippyTransitionInDropTime;
}

// GetMinSpeed (the original's name): the setup's minimum speed for the drive mode the racer had when hit
// (1 air, 2 sea, else land); 0 without a setup. UpdateEffect compares the racer's speed with it.
float WeaponEffect_Flippy::GetMinSpeed() const
{
	float speed = 0.0f;
	const WeaponSetup_Rocket* const setup = m_pSetup;
	if (setup != 0)
	{
		switch (m_driveModeAtHit)
		{
		case ::eDriveMode_Plane:
			speed = setup->m_flippyAirMinSpeed;
			break;
		case ::eDriveMode_Boat:
			speed = setup->m_flippySeaMinSpeed;
			break;
		default:
			speed = setup->m_flippyLandMinSpeed;
			break;
		}
	}
	return speed;
}

// A smooth turn over the effect's progress: x, y and z full turns (y from its base), with y and z
// exchanged when the racer was in drive mode 1 when hit. The first argument is not read.

void WeaponEffect_Flippy::ApplySpin(float, float progress, float baseY, float x, float y, float z)
{
	const float angle = static_cast<float>(progress * static_cast<double>(kPi));
	const float eased = (cos(angle) - 1.0f) * -0.5f;
	const float spinX = static_cast<float>(eased * x * static_cast<double>(kTwoPi));
	const float spinY = static_cast<float>(eased * y * static_cast<double>(kTwoPi) + baseY);
	const float spinZ = static_cast<float>(z * eased * static_cast<double>(kTwoPi));
	SlSimdMath::SlVector4 rotation;
	if (m_driveModeAtHit == ::eDriveMode_Plane)
	{
		SlSimdMath::SlVec(spinX, spinZ, spinY, 0.0f).Store(rotation);
	}
	else
	{
		SlSimdMath::SlVec(spinX, spinY, spinZ, 0.0f).Store(rotation);
	}
	m_pRacer->SetFlippyRotation(rotation);
}

// StopFlipEffect (called from UpdateEffect): the flip particles stop and are let go, and the
// flip sound (9 of weapon 0x11) plays on the racer.

void WeaponEffect_Flippy::StopFlipEffect()
{
	if (m_pFlipParticles != 0)
	{
		m_pFlipParticles->Stop();
		m_pFlipParticles = 0;
	}
	RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kStop_Extra_1, ::kWPN_FLIPPY, m_pRacer, 0, 1);
}

void WeaponEffect_Flippy::ReleaseStatusParticles()
{
	if (m_pStatusParticles != 0)
	{
		m_pStatusParticles->Stop();
		m_pStatusParticles->m_reparentTimer = 1.0f;
		m_pStatusParticles = 0;
	}
}

// OnTriggerHash: the hazard triggers that throw the racer about (spin outs, electro shocks, squashes,
// slowdown shunts) mark the flip target as hit.
void WeaponEffect_Flippy::OnTriggerHash(unsigned int hash)
{
	switch (hash)
	{
	case HASH_SquashHeavy:
	case ::kTrig_Electrify_LightSlowdown:
	case ::kTrig_Electrify_HeavySlowdown:
	case HASH_SpinOutHeavy:
	case HASH_Squash:
	case HASH_SlowdownShuntLight:
	case HASH_SpinOut:
	case HASH_SlowdownShunt:
		m_triggerHit = 1;
		break;
	}
}

// 0x008B64B0 folded on PC with WeaponEffect_Explosion::UpdateService
void WeaponEffect_Flippy::UpdateService(float deltaTime)
{
	WeaponEffect_Base::UpdateService(deltaTime);
}

// InitialiseService: the effect's flags (0x100000) and the flippy's rocket setup (weapon 0x11); its particles stop at full scale and are let go.
void WeaponEffect_Flippy::InitialiseService()
{
	::WeaponEffect_Base::InitialiseService();
	m_statusMask = 0x100000;
	m_pSetup = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(::kWPN_FLIPPY);
	if (m_pStatusParticles != 0)
	{
		m_pStatusParticles->Stop();
		m_pStatusParticles->m_reparentTimer = 1.0f;
		m_pStatusParticles = 0;
	}
}

// A car lifts along the side axis of the track under it, everything else straight up.
void WeaponEffect_Flippy::GetLiftAxis(SlSimdMath::SlVector4& axis)
{
	if (m_driveModeAtHit == ::eDriveMode_Car)
	{
		const SlSimdMath::SlVector4 position = m_pRacer->GetPhysicsBody()->m_shapeTransform.row[3];
		NavRacingLineTracker tracker;
		tracker.UpdatePosition(position, 0);
		const NavRacingLineLocation location = tracker.m_location;
		location.GetTrackUp(&axis);
	}
	else
	{
		axis = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 1.0f);
	}
}

// The racer rises over the lift time, stays for the hold time and comes down over the drop time.
void WeaponEffect_Flippy::ApplyLift(float time)
{
	float scale = 1.0f;
	const float lift = m_pSetup->m_flippyTransitionInLiftTime;
	const float hold = m_pSetup->m_flippyTransitionInHoldTime;
	const float drop = m_pSetup->m_flippyTransitionInDropTime;
	if (time < lift)
	{
		scale = time / lift;
	}
	else
	{
		const float dropStart = lift + hold;
		if (dropStart < time)
		{
			const float left = (drop + dropStart) - time;
			scale = (!(left > 0.0f) ? 0.0f : left) / drop;
		}
	}
	scale *= m_pSetup->m_flippyTransitionInOffset;
	SlSimdMath::SlVector4 axis;
	GetLiftAxis(axis);
	(SlSimdMath::SlVec(axis) * scale).Store(m_pRacer->m_stuntOffset);
}

// What the racer's controls do: 0 gives them back (-1); otherwise only an aeroplane has them changed
// by the flip (the setup's air flips).
void WeaponEffect_Flippy::SetFlipMode(unsigned int flip)
{
	if (flip == 0)
	{
		m_pRacer->m_controlFlip = -1;
		return;
	}
	int mode = 0;
	if (m_driveModeAtHit == ::eDriveMode_Plane)
	{
		const WeaponSetup_Rocket& setup = *m_pSetup;
		if (setup.m_flippyAirFlipX != 0)
		{
			mode = setup.m_flippyAirFlipY != 0 ? 2 : 0;
		}
		else
		{
			mode = setup.m_flippyAirFlipY != 0 ? 1 : -1;
		}
	}
	m_pRacer->m_controlFlip = mode;
}

void WeaponEffect_Flippy::UpdateParticleEffect()
{
	const SlSimdMath::SlMatrix4 matrix = m_pRacer->GetPhysicsBody()->m_shapeTransform;
	if (m_pFlipParticles != 0 && *m_pFlipParticles->GetSystem() != 0)
	{
		SeInstanceParticleSystemNode* const node = m_pFlipParticles->GetSystem()->Get();
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlSimdMath::CopyMatrix(node->m_local, matrix);
	}
	if (m_pTransitionParticles != 0 && *m_pTransitionParticles->GetSystem() != 0)
	{
		SeInstanceParticleSystemNode* const node = m_pTransitionParticles->GetSystem()->Get();
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlSimdMath::CopyMatrix(node->m_local, matrix);
	}
}

// The particle effects come from the world's effect pools and live under the weapon
// manager's effects node; each is moved under it when it has another parent
// (Reparent), restarted and started, and runs for its time.

// StartTransitionPFX: the flip particles (0xF2DC43BA, as long as the setup's three flip phases)
// and the transition particles (0x17FFD20E, with no end), then the transition sound (8 of weapon 0x11) on the racer.
void WeaponEffect_Flippy::StartTransitionPFX()
{
	const SePtr<SeInstanceNode> root(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	if (root.Get() != 0)
	{
		m_pFlipParticles = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_FlippySmoke_01));
		if (m_pFlipParticles != 0)
		{
			if (*m_pFlipParticles->GetSystem() != 0 && (*m_pFlipParticles->GetSystem())->GetParent().Get() != static_cast<SeGraphNode*>(root.Get()))
			{
				m_pFlipParticles->Reparent(root.Get());
			}
			m_pFlipParticles->Restart();
			m_pFlipParticles->Start(0.0f);
			m_pFlipParticles->SetDuration(m_pSetup->m_flippyTransitionInLiftTime + m_pSetup->m_flippyTransitionInHoldTime + m_pSetup->m_flippyTransitionInDropTime);
		}
		m_pTransitionParticles = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_FlippyImpact_01));
		if (m_pTransitionParticles != 0)
		{
			if (*m_pTransitionParticles->GetSystem() != 0 && (*m_pFlipParticles->GetSystem())->GetParent().Get() != static_cast<SeGraphNode*>(root.Get()))
			{
				m_pTransitionParticles->Reparent(root.Get());
			}
			m_pTransitionParticles->Restart();
			m_pTransitionParticles->Start(0.0f);
			m_pTransitionParticles->SetDuration(-1.0f);
		}
	}
	RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Extra_1, ::kWPN_FLIPPY, m_pRacer, 0, 1);
}

// StartStatusPFX: the status particles (0xD9CAC6E0) on the racer's attach node 4, as long as the
// status lasts.
void WeaponEffect_Flippy::StartStatusPFX()
{
	const SePtr<SeInstanceNode> root(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	if (root.Get() == 0)
	{
		return;
	}
	m_pStatusParticles = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_FlippyStatus_01));
	if (m_pStatusParticles == 0)
	{
		return;
	}
	if (*m_pStatusParticles->GetSystem() != 0 && (*m_pStatusParticles->GetSystem())->GetParent().Get() != static_cast<SeGraphNode*>(root.Get()))
	{
		m_pStatusParticles->Reparent(m_pRacer->GetAttachNode(::eVehicleType_Current));
	}
	m_pStatusParticles->Restart();
	m_pStatusParticles->Start(0.0f);
	m_pStatusParticles->SetDuration(m_pSetup->m_flippyMaxTime);
}

// a racer without the status gets it for 60 seconds, the effect resets and the transition
// effect plays; one that has it and is in phase 2 goes to phase 4 (its looping effect stopped,
// and left at full strength) with the transition effect
void WeaponEffect_Flippy::SetStatusEffect(::status_type status)
{
	Racer* const racer = m_pRacer;
	if ((racer->m_statusController.m_activeStatusMask & status) == 0)
	{
		racer->m_statusController.SetStatus(status, 60.0f);
		Reset();
		StartTransitionPFX();
		return;
	}
	if (m_phase != kPhase_Flipped)
	{
		return;
	}
	m_phaseTime = 0.0f;
	m_phase = kPhase_Reflip;
	GameEffectParticleSystem* const loop = m_pStatusParticles;
	if (loop != 0)
	{
		loop->Stop();
		m_pStatusParticles->m_reparentTimer = 1.0f;
		m_pStatusParticles = 0;
	}
	StartTransitionPFX();
}

void WeaponEffect_Flippy::UpdateEffect(float dt)
{
	if (m_effectEnabled != 0)
	{
		const float time = dt + m_phaseTime;
		m_flipping = 0;
		m_landed = 0;
		m_phaseTime = time;
		m_effectEnabled = 1;
		const WeaponSetup_Rocket& setup = *m_pSetup;
		switch (m_phase)
		{
		case kPhase_TransitionIn:
		{
			const float total = setup.m_flippyTransitionInLiftTime + setup.m_flippyTransitionInHoldTime + setup.m_flippyTransitionInDropTime;
			const float progress = time / total < 1.0f ? time / GetTotalTime() : 1.0f;
			ApplySpin(dt, progress, 0.0f, setup.m_flippyTransitionInSpinsX, setup.m_flippyTransitionInSpinsY, setup.m_flippyTransitionInSpinsZ);
			ApplyLift(m_phaseTime);
			SetFlipMode(0);
			if (1.0f <= progress)
			{
				m_phaseTime = 0.0f;
				m_landed = 1;
				m_phase = kPhase_Flipped;
				StopFlipEffect();
				StartStatusPFX();
			}
			break;
		}
		case kPhase_Flipped:
		{
			Racer* const racer = m_pRacer;
			int stop = m_triggerHit;
			if (racer->GetVehicleSpeedMps() < GetMinSpeed())
			{
				stop = 1;
			}
			float maxTime = setup.m_flippyMaxTime;
			if (racer->m_pRacerStats->m_fruitItem == FM_FLIPPYDEFENCE)
			{
				maxTime = maxTime * 0.5f;
			}
			if (maxTime < m_phaseTime)
			{
				racer->HandleScoringMessage(HASH_Score_PowerupFlippySurvived, 0, 1);
				stop = 1;
			}
			if (maxTime - 1.0 < m_phaseTime)
			{
				ReleaseStatusParticles();
			}
			if (racer->GetTransformState() != 1)
			{
				stop = 1;
			}
			if (m_driveModeAtHit == racer->m_driveMode)
			{
				if (stop == 0 && setup.m_flippyEndOnCollision != 0)
				{
					const RacerCollisionListener* const listener = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()))->m_pListener;
					if (listener == 0 || (listener->m_vehicleHit == RacerCollisionListener::kHit_Surface && 1 <= static_cast<int>(listener->m_shuntSeverity)))
					{
						stop = 1;
					}
				}
			}
			else
			{
				stop = 1;
			}
			if (racer->IsInTeleportState(0) || stop != 0)
			{
				ReleaseStatusParticles();
				m_phaseTime = 0.0f;
				m_phase = kPhase_TransitionOut;
			}
			SetFlipMode(1);
			break;
		}
		case kPhase_TransitionOut:
		{
			const float progress = time / setup.m_flippyTransitionOutTime < 1.0f ? time / setup.m_flippyTransitionOutTime : 1.0f;
			ApplySpin(dt, progress, kPi, 0.0f, setup.m_flippyTransitionOutSpins, 0.0f);
			m_flipping = progress > 0.25f;
			if (1.0f <= progress)
			{
				m_phase = kPhase_Finished;
				m_phaseTime = 0.0f;
			}
			SetFlipMode(1);
			break;
		}
		case kPhase_Reflip:
		{
			const float total = setup.m_flippyTransitionInLiftTime + setup.m_flippyTransitionInHoldTime + setup.m_flippyTransitionInDropTime;
			const float progress = time / total < 1.0f ? time / GetTotalTime() : 1.0f;
			ApplySpin(dt, progress, kPi, setup.m_flippyTransitionInSpinsX, setup.m_flippyTransitionInSpinsY, setup.m_flippyTransitionInSpinsZ);
			ApplyLift(m_phaseTime);
			if (1.0f <= progress)
			{
				m_phaseTime = 0.0f;
				m_landed = 1;
				m_phase = kPhase_Finished;
				StopFlipEffect();
			}
			SetFlipMode(1);
			break;
		}
		case kPhase_Finished:
		{
			Racer* const racer = m_pRacer;
			m_effectEnabled = 0;
			racer->m_statusController.ClearStatus(::status_Flippy);
			SetFlipMode(0);
			m_flipping = 0;
			RacerSlowdownService* const slowdown = static_cast<RacerSlowdownService*>(racer->m_services.GetService(ServiceHash_RACERSLOWDOWNSERVICE));
			if (slowdown != 0 && slowdown->IsSlowing())
			{
				slowdown->Reset();
			}
			break;
		}
		default:
			SetFlipMode(0);
			m_phase = kPhase_TransitionIn;
			m_phaseTime = 0.0f;
			break;
		}
	}
	m_triggerHit = 0;
	UpdateParticleEffect();
}
