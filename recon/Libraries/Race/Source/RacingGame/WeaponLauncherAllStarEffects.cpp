
#include "Libraries/Race/Source/Driver.h"
#include "GameAudioManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "GenericWeaponEffect.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "WeaponHelpers.h"
#include "WeaponLauncherAllStarEffects.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/WeaponSetup_AllStar.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/WeaponFx_functions.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/WeaponFx.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "WeaponFxClasses.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include <float.h>
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The launcher part of an All-Star move that owns its visual effects: the racer and four generic weapon effects (0x194
// bytes each). When the character's All-Star setup says so the driver model is hidden while the move runs.
// The effects follow the racer: its body frame, or (when the All-Star setup's track oriented parameters are set) a frame
// from the plane body's side / up / forward rows at its position rolled about its forward axis by a lagged roll (the
// roll models' own roll, up to two model nodes, and their count). The roll goes towards the maximum (degrees) times the
// sign of the steering lean (of the plane body) times (|lean| / (pi/2), at most 1) to the setup's exponent, at the
// setup's rate (degrees per second). The effect that follows the racer body itself: a countdown (-1 off).
// The launcher starts: no group, no rolls, no models.

namespace
{
	const unsigned int kNoAnim = 0x9C5034C8;

	const float kExpireTime = 2.0f;
	const float kNotExpiring = -1.0f;

// Whether the racer is the Sega bot, by its character's name hash.

	// the plane body's frame at the racer's position
	// kept: a function of the original's anonymous namespace
	void GetAircraftTransform(const Racer& racer, SlSimdMath::SlMatrix4& out)
	{
		out.row[0] = static_cast<const SlAeroplane*>(racer.m_models[::eVehicleType_Plane].m_pBody)->m_sideAxis;
		out.row[1] = static_cast<const SlAeroplane*>(racer.m_models[::eVehicleType_Plane].m_pBody)->m_yawAxis;
		out.row[2] = static_cast<const SlAeroplane*>(racer.m_models[::eVehicleType_Plane].m_pBody)->m_rollAxis;
		out.row[3] = const_cast<Racer&>(racer).GetPhysPosition();
	}

	// the racer is Segabot (its function static segabot)
	// kept: a function of the original's anonymous namespace
	bool IsSegabot(const Racer& racer)
	{
		static const unsigned int segabot = Hash("segabot");
		return racer.m_pRacerInfo->m_hash == segabot;
	}
}

int WeaponLauncherAllStarEffects::OnLaunchRequested()
{
	Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		// queue the character's transformation animation and tell the HUD
		const RacerInfo* const record = racer->m_pRacerInfo;
		if (record != 0 && static_cast<unsigned int>(record->m_allStarAttackAnimHash) != kNoAnim)
		{
			racer->m_pendingAllStarAnim = static_cast<unsigned int>(record->m_allStarAttackAnimHash);
		}
		const unsigned int view = m_pRacer->m_view;
		if (view != Racer::kNoView)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_STAR_BAR_FIRE_ALL, view, 0, 0);
		}
	}
	return 1;
}

int WeaponLauncherAllStarEffects::OnUpdatePendingLaunch()
{
	// pending until the transformation animation has been taken
	const Racer* const racer = m_pRacer;
	bool ready = true;
	if (racer != 0)
	{
		ready = static_cast<unsigned int>(racer->m_pendingAllStarAnim) == 0;
		if (ready && WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(racer)->m_params.m_hideDriverOnLaunch != 0)
		{
			Driver* const driver = m_pRacer->m_pDriver;
			if (driver != 0)
			{
				driver->Disable(1, 1);
			}
		}
	}
	return !ready;
}

int WeaponLauncherAllStarEffects::IsAbleToReload(WeaponType type) const
{
	const Racer* const racer = m_pRacer;
	if (racer != 0 && WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(racer)->m_params.m_hideDriverOnLaunch != 0)
	{
		return RaceHandler::m_pWorld->m_pWeaponManager
			->GetActiveWeapon(static_cast<unsigned int>(type), m_pRacer) == 0;
	}
	return 1;
}

void WeaponLauncherAllStarEffects::DestroyEffects()
{
	m_expireEffect.Destroy();
	m_reloadEffect.Destroy();
	m_allocateEffect.Destroy();
	m_commonEffect.Destroy();

	const Racer* const racer = m_pRacer;
	if (racer != 0 && racer->m_pDriver != 0 && WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(racer)->m_params.m_hideDriverOnLaunch != 0)
	{
		m_pRacer->m_pDriver->Enable(1, 1);
	}
}

namespace
{
	// the roll eased towards the plane's track roll
	// kept: a function of the original's anonymous namespace
	void LerpRoll(const Racer& racer, float maxRoll, float rate, float exponent, float dt, float& roll)
	{
		const SlAeroplane* const plane = static_cast<const SlAeroplane*>(racer.m_models[::eVehicleType_Plane].m_pBody);
		const float sign = plane->m_trackRoll < 0.0f ? -1.0f : 1.0f;
		float amount = static_cast<float>(fabsf(plane->m_trackRoll) / static_cast<double>(kHalfPi));
		if (amount < 0.0f)
		{
			amount = 0.0f;
		}
		else if (amount > 1.0f)
		{
			amount = 1.0f;
		}
		const float target = static_cast<float>(powf(amount, exponent) * sign * (maxRoll * static_cast<double>(kDegreesToRadians)));
		const float step = static_cast<float>(rate * static_cast<double>(kDegreesToRadians) * dt);
		if (roll < target)
		{
			roll = roll + step;
			if (target < roll)
			{
				roll = target;
			}
		}
		else if (target < roll)
		{
			roll = roll - step;
			if (roll < target)
			{
				roll = target;
			}
		}
	}
}
void WeaponFx::GetTrackOrientedTransform(const Racer& racer, const AllStarGenericFxSetupParams& params, float dt, float& roll, SlSimdMath::SlMatrix4& out)
{
	LerpRoll(racer, params.m_maxRoll, params.m_rollRate, params.m_rollRatePow, dt, roll);
	GetAircraftTransform(racer, out);
	SlMatrix_RotateLocalZ(out, roll);
}

void WeaponLauncherAllStarEffects::OnDestroy(unsigned int)
{
	DestroyEffects();
	Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		const RacerInfo* const record = racer->m_pRacerInfo;
		if (record != 0)
		{
			// the character's "All-Star over" sound
			const AllStarWeaponAudioInfo* const audio = GameDatabase::GetAllStarWeaponAudio(record->m_hash);
			if (audio != 0)
			{
				RaceHandler::m_pWorld->m_pAudioManager
					->PlaySoundOnRacer(audio->m_events[9], m_pRacer, 1, 1);
			}
		}
	}
}

void WeaponLauncherAllStarEffects::OnCreate()
{
	m_countdown = kNotExpiring;
	m_pGroup = 0;
	m_trackRoll = 0.0f;
	m_pTrailParams = 0;
	m_modelRoll = 0.0f;
	m_numModels = 0;
	for (int i = 0; i < 2; ++i)
	{
		m_models[i] = 0;
		SlSimdMath::SlVec(g_SlVector4_Zero).Store(m_modelPositions[i]);
	}
}

namespace
{
	// The first two children of the model's first child, when both are entities, and where they sit
	// kept: a function of the original's anonymous namespace
	int FindSegabotWingmen(SePtr<SeInstanceTransformNode> model, SePtr<SeInstanceTransformNode>* nodes, SlSimdMath::SlVector4* positions)
	{
		using namespace SlSimdMath;
		int found = 0;
		if (model != 0 && model->m_pFirstChild != 0 && nodes != 0)
		{
			const SePtr<SeGraphNode> first = model->m_pFirstChild->m_pFirstChild;
			if (first != 0 && first->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI))
			{
				const SePtr<SeGraphNode> second = first->m_pNextSibling;
				if (second != 0 && second->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI))
				{
					SeInstanceTransformNode* const firstEntity = static_cast<SeInstanceTransformNode*>(first.Get());
					SeInstanceTransformNode* const secondEntity = static_cast<SeInstanceTransformNode*>(second.Get());
					nodes[0] = SePtr<SeInstanceTransformNode>(firstEntity);
					nodes[1] = SePtr<SeInstanceTransformNode>(secondEntity);
					ClearW(SlVec(firstEntity->m_local.row[3])).Store(positions[0]);
					ClearW(SlVec(secondEntity->m_local.row[3])).Store(positions[1]);
					found = 1;
				}
			}
		}
		return found;
	}

	// Up to maxNodes scene nodes of the effect's model assets
	// kept: a function of the original's anonymous namespace
	int FindModels(GenericWeaponEffect& effect, SePtr<SeInstanceTransformNode>* nodes, unsigned int maxNodes)
	{
		int found = 0;
		if (effect.m_hasModel != 0)
		{
			for (unsigned int i = 0; i < effect.m_numAssets && found != maxNodes; ++i)
			{
				const GenericWeaponEffectSlot& slot = effect.m_slots[i];
				if (slot.m_pSetup != 0 && slot.m_pSetup->m_type == WeaponFx::AssetType_Model && slot.GetSceneNode() != 0)
				{
					nodes[found] = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(slot.GetSceneNode().Get()));
					++found;
				}
			}
		}
		return found;
	}
}

WeaponLauncherAllStarEffects::WeaponLauncherAllStarEffects()
{
	m_pRacer = 0;
	OnCreate();
}

// The character's All-Star sound and the common and allocate effects on the vehicle and the driver;
// the Sega bot's model has two entities that roll.
void WeaponLauncherAllStarEffects::OnAllocate()
{
	if (m_pRacer == 0)
	{
		return;
	}
	const RacerInfo* const record = m_pRacer->m_pRacerInfo;
	if (record != 0)
	{
		const AllStarWeaponAudioInfo* const audio = GameDatabase::GetAllStarWeaponAudio(record->m_hash);
		if (audio != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(audio->m_events[8], m_pRacer, 1, 1);
		}
	}
	m_pGroup = WeaponFx::GetDefinitionGroupForRacer(*m_pRacer, WeaponFx::FxDefinitionType_AllStar);
	m_pTrailParams = &WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(m_pRacer)->m_params.m_trail;
	if (m_pGroup == 0)
	{
		return;
	}
	const float kForever = FLT_MAX;
	const SePtr<SeInstanceNode> root(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	SeInstanceNode* entities[2];
	entities[0] = m_pRacer->GetVehicleModel(::eVehicleType_Plane)->m_pEntity.Get();
	entities[1] = m_pRacer->m_isAlternateVersion != 0 ? m_pRacer->m_pDriver->GetAltDriverModel() : m_pRacer->m_pDriver->GetDriverModel();
	unsigned int entityIds[2];
	entityIds[0] = WeaponFx::FxVehicleEntityId;
	entityIds[1] = WeaponFx::FxCharacterEntityId;
	m_commonEffect.Create(root, m_pGroup, WeaponFx::Context_Common, kForever, m_pTrailParams, 0, entities, entityIds, 2);
	m_commonEffect.TriggerAnims(0);
	m_allocateEffect.Create(root, m_pGroup, WeaponFx::Context_OnAllocate, kForever, m_pTrailParams, &m_commonEffect, entities, entityIds, 2);
	m_allocateEffect.Update(m_pRacer->GetPhysicsBody()->m_shapeTransform);
	m_allocateEffect.TriggerAnims(0);
	if (IsSegabot(*m_pRacer))
	{
		SePtr<SeInstanceTransformNode> model;
		if (FindModels(m_commonEffect, &model, 1) == 1 && FindSegabotWingmen(model, m_models, m_modelPositions) != 0)
		{
			m_numModels = 2;
		}
	}
}
void WeaponLauncherAllStarEffects::UpdateModels(float dt, SlSimdMath::SlMatrix4& out)
{
	Racer* const racer = m_pRacer;
	const AllStarGenericFxSetupParams& fx = WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(racer)->m_params.m_launcherFx;
	LerpRoll(*m_pRacer, fx.m_maxRoll, fx.m_rollRate, fx.m_rollRatePow, dt,
		m_modelRoll);
	using namespace SlSimdMath;
	SlMatrix4A matrix;
	CopyMatrix(matrix.AsMatrix4(), g_SlMatrix4_Identity);
	SlMatrix_RotateLocalZ(matrix.AsMatrix4(), m_modelRoll);
	const SlMatN rows(SlVec(matrix.r0), SlVec(matrix.r1), SlVec(matrix.r2), SlVec(matrix.r3));
	for (unsigned int i = 0; i < m_numModels && i < 2; ++i)
	{
		SeInstanceTransformNode* const node = m_models[i];
		if (node != 0)
		{
			rows.Store(node->m_local);
			node->m_bLocalChanged = 1;
			node->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
			}
		}
	}
	GetAircraftTransform(*m_pRacer, out);
}

// the reload effect restarts on the racer's body, the HUD hears of it, human racers hear
// "Play_AS_Reload" and, when the move hides the driver, the driver comes back with the
// character's All-Star sound
void WeaponLauncherAllStarEffects::OnReload()
{
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	m_reloadEffect.Destroy();
	const unsigned int view = m_pRacer->m_view;
	if (view != Racer::kNoView)
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_STAR_BAR_RELOAD_ALL, view, 0, 0);
	}
	const int control = m_pRacer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
	{
		// the output for the racer's controller (category 3; returns 0 on PC).
		const unsigned int listener = RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(
			static_cast<EControlTypes>(control), 3);
		GameAudioManager* const audio = RaceHandler::m_pWorld->m_pAudioManager;
		audio->Play2DSound(SlAudio_Wwise::GetIDFromString("Play_AS_Reload"), 0, listener);
	}
	if (m_pGroup != 0)
	{
		const SePtr<SeInstanceNode> root(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
		m_reloadEffect.Create(root, m_pGroup, WeaponFx::Context_OnReload, kExpireTime,
			m_pTrailParams, 0, 0, 0, 0);
		m_reloadEffect.Update(m_pRacer->GetPhysicsBody()->m_shapeTransform);
	}
	if (WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(m_pRacer)->m_params.m_hideDriverOnLaunch != 0)
	{
		m_pRacer->m_pDriver->Enable(1, 1);
		const AllStarWeaponAudioInfo* const audio = GameDatabase::GetAllStarWeaponAudio(m_pRacer->m_pRacerInfo->m_hash);
		if (audio != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(audio->m_events[10], m_pRacer, 1, 1);
		}
	}
}

// the first call starts the two second expiry (the expire effect, its animations, the other
// effects' particles stopping); ready once the timer has run out
int WeaponLauncherAllStarEffects::ReadyToDestroy()
{
	if (m_countdown == kNotExpiring)
	{
		m_countdown = kExpireTime;
		if (m_pGroup != 0)
		{
			const SePtr<SeInstanceNode> root(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
			m_expireEffect.Create(root, m_pGroup, WeaponFx::Context_OnExpire, kNotExpiring,
				m_pTrailParams, &m_commonEffect, 0, 0, 0);
			m_expireEffect.TriggerAnims(0);
		}
		m_commonEffect.StopParticleSystems();
		m_allocateEffect.StopParticleSystems();
		m_reloadEffect.StopParticleSystems();
		if (m_pRacer != 0)
		{
			m_pRacer->m_pendingAllStarAnim = 0;
		}
	}
	return m_countdown == 0.0f;
}

void WeaponLauncherAllStarEffects::Update(float dt)
{
	Racer* const racer = m_pRacer;
	const AllStarGenericFxSetupParams& fx = WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(racer)->m_params.m_launcherFx;
	SlSimdMath::SlMatrix4 matrix;
	if (fx.m_orientToTrack == 0)
	{
		const SlSimdMath::SlMatrix4& transform = m_pRacer->GetPhysicsBody()->m_shapeTransform;
		matrix.row[0] = transform.row[0];
		matrix.row[1] = transform.row[1];
		matrix.row[2] = transform.row[2];
		matrix.row[3] = transform.row[3];
	}
	else
	{
		WeaponFx::GetTrackOrientedTransform(*m_pRacer, fx, dt,
			m_trackRoll, matrix);
		if (m_numModels != 0)
		{
			UpdateModels(dt, matrix);
		}
	}
	m_commonEffect.Update(matrix);
	m_allocateEffect.Update(matrix);
	m_reloadEffect.Update(m_pRacer->GetPhysicsBody()->m_shapeTransform);
	m_expireEffect.Update(matrix);
	if (m_countdown != -1.0f)
	{
		const float left = m_countdown - dt;
		m_countdown = left;
		if (left < 0.0f)
		{
			m_countdown = 0.0f;
		}
	}
}
