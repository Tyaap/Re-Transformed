#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionListener.h"
#include "CarRaceStats.h"
#include "VehicleModel.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Racer.h"
#include "RacerSlowdownService.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "ServiceList.h"
#include "StatusEffect.h"
#include "WeaponEffect_Flippy.h"
#include "WeaponEffect_UFO.h"
#include "WeaponSetup_Rocket.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "GenHashTable_GameHashes.h"
#include "GenHashTable_FruitMachineAwardHashes.h"
#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "WeaponSetupManager.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "World.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SePtr.h"
#include "GameEffect.h"
#include "GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "VehicleAudioTweaks.h"
#include <math.h>

// an int in the original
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

float WeaponEffect_Flippy::GetTransitionInTime() const
{
	return m_pSetup->m_flippyTransitionInHoldTime + m_pSetup->m_flippyTransitionInLiftTime + m_pSetup->m_flippyTransitionInDropTime;
}

// the setup's minimum speed for the drive mode the racer had when hit (1 air, 2 sea, else land); 0 without a setup.
// UpdateEffect compares the racer's speed with it.
float WeaponEffect_Flippy::GetMinSpeed() const
{
	float speed = 0.0f;
	const WeaponSetup_Rocket* const setup = m_pSetup;
	if (setup != 0)
	{
		switch (m_driveModeAtHit)
		{
		case eDriveMode_Plane:
			speed = setup->m_flippyAirMinSpeed;
			break;
		case eDriveMode_Boat:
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
void WeaponEffect_Flippy::UpdateFlippyRotation(float, float progress, float baseY, float x, float y, float z)
{
	const float angle = static_cast<float>(progress * static_cast<double>(kPi));
	const float eased = (cos(angle) - 1.0f) * -0.5f;
	const float spinX = static_cast<float>(eased * x * static_cast<double>(kTwoPi));
	const float spinY = static_cast<float>(eased * y * static_cast<double>(kTwoPi) + baseY);
	const float spinZ = static_cast<float>(z * eased * static_cast<double>(kTwoPi));
	SlSimdMath::SlVector4 rotation;
	if (m_driveModeAtHit == eDriveMode_Plane)
	{
		SlSimdMath::SlVec(spinX, spinZ, spinY, 0.0f).Store(rotation);
	}
	else
	{
		SlSimdMath::SlVec(spinX, spinY, spinZ, 0.0f).Store(rotation);
	}
	m_pRacer->SetFlippyRotation(rotation);
}

// the flip particles stop and are let go, and the flippy stop sound plays on the racer.
void WeaponEffect_Flippy::EndTransitionPFX()
{
	if (m_pFlipParticles != 0)
	{
		m_pFlipParticles->Stop();
		m_pFlipParticles = 0;
	}
	RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(kStop_Extra_1, kWPN_FLIPPY, m_pRacer, 0, 1);
}

void WeaponEffect_Flippy::EndStatusPFX()
{
	if (m_pStatusParticles != 0)
	{
		m_pStatusParticles->Stop();
		m_pStatusParticles->m_reparentTimer = 1.0f;
		m_pStatusParticles = 0;
	}
}

// the hazard triggers that throw the racer about (spin outs, electro shocks, squashes,
// slowdown shunts) mark the flip target as hit.
void WeaponEffect_Flippy::OnTriggerPhantomCollision(unsigned int hash)
{
	switch (hash)
	{
	case HASH_SquashHeavy:
	case kTrig_Electrify_LightSlowdown:
	case kTrig_Electrify_HeavySlowdown:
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

// the effect's flags (0x100000) and the flippy's rocket setup; its particles stop at full scale and are let go.
void WeaponEffect_Flippy::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = 0x100000;
	m_pSetup = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(kWPN_FLIPPY);
	if (m_pStatusParticles != 0)
	{
		m_pStatusParticles->Stop();
		m_pStatusParticles->m_reparentTimer = 1.0f;
		m_pStatusParticles = 0;
	}
}

// A car lifts along the side axis of the track under it, everything else straight up.
SlSimdMath::SlVector4 WeaponEffect_Flippy::CalcSurfaceNormal()
{
	SlSimdMath::SlVector4 axis;
	if (m_driveModeAtHit == eDriveMode_Car)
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
	return axis;
}

// The racer rises over the lift time, stays for the hold time and comes down over the drop time.
void WeaponEffect_Flippy::UpdateFlippyOffset(float time)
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
	const SlSimdMath::SlVector4 axis = CalcSurfaceNormal();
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
	if (m_driveModeAtHit == eDriveMode_Plane)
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

// The flip particles (FlippySmoke_01, for as long as the setup's three flip phases) and the transition
// particles (FlippyImpact_01, with no end) come from the effect pool and are moved under the weapon manager's
// effects node when they have another parent; each is restarted and started. Then the transition sound plays
// on the racer.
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
			// (the original looked at the flip particles' parent)
			if (*m_pTransitionParticles->GetSystem() != 0 && (*m_pTransitionParticles->GetSystem())->GetParent().Get() != static_cast<SeGraphNode*>(root.Get()))
			{
				m_pTransitionParticles->Reparent(root.Get());
			}
			m_pTransitionParticles->Restart();
			m_pTransitionParticles->Start(0.0f);
			m_pTransitionParticles->SetDuration(-1.0f);
		}
	}
	RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(kPlay_Extra_1, kWPN_FLIPPY, m_pRacer, 0, 1);
}

// the status particles (FlippyStatus_01) on the racer's attach node, as long as the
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
		m_pStatusParticles->Reparent(m_pRacer->GetAttachNode(eVehicleType_Current));
	}
	m_pStatusParticles->Restart();
	m_pStatusParticles->Start(0.0f);
	m_pStatusParticles->SetDuration(m_pSetup->m_flippyMaxTime);
}

// a racer without the status gets it for 60 seconds, the effect resets and the transition
// effect plays; one that has it and is in phase 2 goes to phase 4 (its looping effect stopped,
// and left at full strength) with the transition effect
void WeaponEffect_Flippy::SetStatusEffect(status_type status)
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
		switch (m_phase)
		{
		case kPhase_TransitionIn:
		{
			const float total = m_pSetup->m_flippyTransitionInLiftTime + m_pSetup->m_flippyTransitionInHoldTime + m_pSetup->m_flippyTransitionInDropTime;
			const float progress = time / total < 1.0f ? time / GetTransitionInTime() : 1.0f;
			UpdateFlippyRotation(dt, progress, 0.0f, m_pSetup->m_flippyTransitionInSpinsX, m_pSetup->m_flippyTransitionInSpinsY, m_pSetup->m_flippyTransitionInSpinsZ);
			UpdateFlippyOffset(m_phaseTime);
			SetFlipMode(0);
			if (1.0f <= progress)
			{
				m_phaseTime = 0.0f;
				m_landed = 1;
				m_phase = kPhase_Flipped;
				EndTransitionPFX();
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
			float maxTime = m_pSetup->m_flippyMaxTime;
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
				EndStatusPFX();
			}
			if (racer->GetTransformState() != 1)
			{
				stop = 1;
			}
			if (m_driveModeAtHit == racer->m_driveMode)
			{
				if (stop == 0 && m_pSetup->m_flippyEndOnCollision != 0)
				{
					const RacerCollisionListener* const listener = racer->GetVehicleModel(static_cast<eVehicleTypes>(racer->GetVehicleModelType()))->m_pListener;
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
				EndStatusPFX();
				m_phaseTime = 0.0f;
				m_phase = kPhase_TransitionOut;
			}
			SetFlipMode(1);
			break;
		}
		case kPhase_TransitionOut:
		{
			const float progress = time / m_pSetup->m_flippyTransitionOutTime < 1.0f ? time / m_pSetup->m_flippyTransitionOutTime : 1.0f;
			UpdateFlippyRotation(dt, progress, kPi, 0.0f, m_pSetup->m_flippyTransitionOutSpins, 0.0f);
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
			const float total = m_pSetup->m_flippyTransitionInLiftTime + m_pSetup->m_flippyTransitionInHoldTime + m_pSetup->m_flippyTransitionInDropTime;
			const float progress = time / total < 1.0f ? time / GetTransitionInTime() : 1.0f;
			UpdateFlippyRotation(dt, progress, kPi, m_pSetup->m_flippyTransitionInSpinsX, m_pSetup->m_flippyTransitionInSpinsY, m_pSetup->m_flippyTransitionInSpinsZ);
			UpdateFlippyOffset(m_phaseTime);
			if (1.0f <= progress)
			{
				m_phaseTime = 0.0f;
				m_landed = 1;
				m_phase = kPhase_Finished;
				EndTransitionPFX();
			}
			SetFlipMode(1);
			break;
		}
		case kPhase_Finished:
		{
			Racer* const racer = m_pRacer;
			m_effectEnabled = 0;
			racer->m_statusController.ClearStatus(status_Flippy);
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
