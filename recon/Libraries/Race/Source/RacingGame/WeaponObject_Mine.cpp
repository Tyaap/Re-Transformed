#include "Libraries/Race/Source/GameEffect.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "CollisionTypes.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "WeaponHelpers.h"
#include "WeaponLaunchProperties.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "WeaponObject_Mine.h"
#include "Libraries/Race/Source/WeaponSetup_Mine.h"
#include "WeaponTargetAquisition.h"
#include "Libraries/Race/Source/World.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimdFloat.h"
#include "GenericWeaponEffect.h"
#include "WeaponSinMovement.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <new>
#include <xmmintrin.h>
#include "SeCore/Common/SeTickRate.h"

namespace
{
	__declspec(align(16)) const float kTwoVector[4] = { 2.0f, 2.0f, 2.0f, 2.0f };

	__declspec(align(16)) const float kMineUpW[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
	__declspec(align(16)) const float kMineUp[4] = { 0.0f, 1.0f, 0.0f, 0.0f };

	// Guessed: the names. UpdateTrackTarget's mode: what the mine moves over.
	enum
	{
		kMove_Track = 0,
		kMove_Water = 1,
		kMove_Air = 2
	};
}

unsigned int g_ui_se_entity_pufferfish_Hash = FnvHashString("assets/default/weapons/scenes/puffer_entity.mb:se_entity_root_pufferfish.model");  // 0x00BDF424
unsigned int g_ui_se_anim_clip_pufferfish_weaponon_Hash = FnvHashString("assets/default/weapons/scenes/puffer_entity.mb:se_entity_root_pufferfish|se_animator_puffer|se_anim_stream_puffer|weapon_on.anim");  // 0x00BDF428

unsigned int g_ui_se_anim_clip_pufferfish_weaponidle_Hash = FnvHashString("assets/default/weapons/scenes/puffer_entity.mb:se_entity_root_pufferfish|se_animator_puffer|se_anim_stream_puffer|weapon_idle.anim");  // 0x00BDF42C
unsigned int g_ui_se_anim_clip_pufferfish_intoidle01_Hash = FnvHashString("assets/default/weapons/scenes/puffer_entity.mb:se_entity_root_pufferfish|se_animator_puffer|se_anim_stream_puffer|into_idle01.anim");  // 0x00BDF430
unsigned int g_ui_se_anim_clip_pufferfish_weaponidle02_Hash = FnvHashString("assets/default/weapons/scenes/puffer_entity.mb:se_entity_root_pufferfish|se_animator_puffer|se_anim_stream_puffer|weapon_idle02.anim");  // 0x00BDF434
unsigned int g_ui_se_anim_clip_pufferfish_weaponoff_Hash = FnvHashString("assets/default/weapons/scenes/puffer_entity.mb:se_entity_root_pufferfish|se_animator_puffer|se_anim_stream_puffer|weapon_off.anim");  // 0x00BDF438

// Guessed: the k* names.

// name guessed.
void WeaponObject::SetModelMatrix(const SlSimdMath::SlMatrix4& matrix)
{
	m_model = matrix;
}

WeaponObject_Mine::WeaponObject_Mine()
{
	m_pSetup = 0;
	m_pWeapon = 0;
	m_pEffect = 0;
	m_state = -1;
	m_innerTrackingRadius = 0;
	m_outerTrackingRadius = 0;
	m_transform = g_SlVector4_Zero;
	m_rearFired = 0;
	m_firstStep = 0;
	m_groundOffset = g_SlVector4_Zero;
}

void WeaponObject_Mine::InitialiseTargeting(WeaponLaunchProperties* launch)
{
	if (m_pWeapon == 0 || m_pSetup == 0 || m_pSetup->m_homingEnabled == 0 || launch == 0)
	{
		return;
	}
	m_pWeapon->m_targetting.Initialise(m_pWeapon, RaceHandler::m_eRaceType != eRaceType_Arena);
	m_pWeapon->m_targetting.SetIgnoreRacers(launch);
	m_pWeapon->m_targetting.m_blockingDistance = 0.0f;
	m_pWeapon->m_targetting.m_maxLockDistance = m_pSetup->m_homingMaxRange;
	m_pWeapon->m_targetting.m_minLockDistance = 2.0f;
	m_pWeapon->m_targetting.m_searchTime = -1.0f;
	if (launch->m_targetIndex >= 0)
	{
		Racer* const target = RaceHandler::GetCar(launch->m_targetIndex);
		m_pWeapon->m_targetting.m_targetPending = 1;
		m_pWeapon->m_targetting.m_pPendingTarget = target;
	}
}

// with targeting on, the mine's direction turns towards the target at the setup's rate
void WeaponObject_Mine::UpdateForwardTargeting(float dt)
{
	if (m_pWeapon == 0 || m_pSetup == 0 || m_pSetup->m_homingEnabled == 0)
	{
		return;
	}
	if (RaceHandler::m_eRaceType != eRaceType_Arena)
	{
		m_pWeapon->m_tracker.UpdatePosition(m_position, 0);
	}
	m_pWeapon->m_targetting.m_forward = m_direction;
	m_pWeapon->m_targetting.Update(dt);
	Racer* const target = m_pWeapon->m_targetting.m_pTarget;
	if (target == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	const SlVec toTarget = SlVec(target->GetPhysPosition()) - m_position;
	// (the original's "direction += to target * rate * dt" at 60 updates a second, as a share of the way)
	const float pull = m_pSetup->m_homingDirBlendRate / 60.0f;
	((Normalise3(toTarget) - m_direction) * SlVec::Splat(SeTickRate::FractionOfShare(pull / (1.0f + pull), dt)) + m_direction).Store(m_direction);
	Normalise3(SlVec(m_direction)).Store(m_direction);
}

void WeaponObject_Mine::UpdateCollision(float dt)
{
	using namespace SlSimdMath;
	if (m_dropped == 0)
	{
		const float travel = m_speed * dt * 0.75f;
		const float stretch = travel / m_pSetup->m_projHitRadius > 1.0f ? travel / m_pSetup->m_projHitRadius : 1.0f;
		const SlMatrix4& m = m_pWeapon->m_model;
		const SlVec x = Normalise3(SlVec(m.row[0]));
		const SlVec y = Normalise3(SlVec(m.row[1]));
		const SlVec z = Cross3(x, y);
		const SlVec up = Cross3(z, x);
		SlMatrix4R box;
		Multiply(SlMat(SlVec(cXAxis), SlVec(cYAxis), SlVec(0.0f, 0.0f, stretch, 0.0f), SlVec(cWAxis)), SlMat(x, up, z, SlVec(m.row[3]))).Store(box.AsMatrix4());
		const SlVector4 offset = SlVec(_mm_set_ss(1e-20f));
		m_pWeapon->CheckCollision(0, offset, &box.AsMatrix4());
	}
	else
	{
		const SlVector4 offset = SlVec(cZero);
		m_pWeapon->CheckCollision(0, offset, 0);
	}
}

void WeaponObject_Mine::Detonate_Mine(Racer* racer)
{
	m_pWeapon->PlaySound(kStop_Extra_2, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(kPlay_FadeAway, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(kPlay_PerformAction, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->Explode(racer);
}

void WeaponObject_Mine::Destroy_Mine(int reason)
{
	if (m_pEffect != 0)
	{
		m_pEffect->Stop();
		m_pEffect = 0;
	}
	if (m_pWeapon != 0)
	{
		EndEffect(m_pWeapon->m_pAnimation, reason);
		m_pWeapon->m_pAnimation = 0;
	}
}

void WeaponObject_Mine::TriggerReloadEffect()
{
	GameEffect* const effect = static_cast<GameEffect*>(
		RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_PufferPop_01));
	Racer* const owner = m_pWeapon->m_pOwnerRacer;
	SeInstanceTransformNode* node = owner->GetVehicleBodyLocator(eVehicleType_Current);
	if (node == 0)
	{
		node = owner->GetAttachNode(eVehicleType_Current);
	}
	if (effect != 0 && node != 0)
	{
		effect->Reparent(node);
		effect->Restart();
		effect->Start(0.0f);
		effect->SetDuration(-1.0f);
	}
}

void WeaponObject_Mine::SetWeaponObject(WeaponObject* weapon)
{
	m_pWeapon = weapon;
}

int WeaponObject_Mine::RepositionOnLand(SlSimdMath::SlVector4* position)
{
	using namespace SlSimdMath;
	float range = 8.0f;
	float below = -3.0f;
	const SlVector4 normal = m_normal;
	SlVector4 start = *position;
	const SlVector4 down = SlVec::Zero() - SlVec(normal);
	if (m_fallSpeed > 0.0f && RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		range = 1.0f;
		below = -1.0f;
	}
	const SlVector4 probeBelow = SimdFloat(below);
	const SlVector4 probeRange = SimdFloat(range);
	SlVector4 hit = start;
	SlVector4 hitNormal;
	SlVec result;
	SlVec resultNormal;
	int found = 0;
	if (m_pWeapon->GetSurfacePoint(*position, down, probeRange, probeBelow, hit, hitNormal) != 0)
	{
		m_fallSpeed = 0.0f;
		const SlVec side = Cross3(SlVec(hitNormal), SlVec(m_direction));
		Cross3(side, SlVec(hitNormal)).Store(m_direction);
		Normalise3(SlVec(m_direction)).Store(m_direction);
		result = SlVec(hit);
		resultNormal = SlVec(hitNormal);
		found = 1;
	}
	else
	{
		const float clock = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
		const float kFallAcceleration = 50.0f;
		m_fallSpeed = clock * kFallAcceleration + m_fallSpeed;
		const float step = SeTickRate::MoveSpeed(m_fallSpeed, kFallAcceleration, clock) * clock;
		start = SlVec::Splat(step) * SlVec(down) + SlVec(start);
		start.W() = 1.0f;
		result = SlVec(start);
		resultNormal = SlVec(normal);
	}
	resultNormal.Store(m_normal);
	result.Store(*position);
	return found;
}

// mines of the same launch group that sit closer than two radii push the position apart
SlSimdMath::SlVector4 WeaponObject_Mine::PushApartGroupMates(float strength, const SlSimdMath::SlVector4& position)
{
	SlSimdMath::SlVector4 result(position);
	WeaponObject* group[3];
	int count = 0;
	RaceHandler::m_pWorld->m_pWeaponManager
		->GetActiveWeaponsFromLaunchGroup(m_pWeapon->m_pOwnerRacer, m_pWeapon->m_launchGroup, group, 3, count);
	if (count > 1)
	{
		WeaponObject* const self = m_pWeapon;
		for (int i = 0; i < count; ++i)
		{
			WeaponObject* const other = group[i];
			if (other == self)
			{
				continue;
			}
			const SlSimdMath::SlVec apart = SlSimdMath::SlVec(self->m_position) - SlSimdMath::SlVec(other->m_position);
			if (SlSimdMath::Sqrt(SlSimdMath::LengthSq3(apart)).X() < self->m_hitRadius * 2.0f)
			{
				result = SlSimdMath::SlVec::Splat(strength * 2.0f) * apart + SlSimdMath::SlVec(result);
				result.W() = 1.0f;
			}
		}
	}
	return result;
}

void WeaponObject_Mine::CalculateScaleTransform(SlSimdMath::SlMatrix4& out, const WeaponObject* weapon)
{
	using namespace SlSimdMath;
	StoreIdentity(out);
	WeaponObject::CreateScaleModel(&out, SlSimdFloat(weapon->m_modelScale), SlSimdFloat(weapon->m_modelScale), SlSimdFloat(weapon->m_modelScale));
	MultiplyStored(out, weapon->m_model).Store(out);
}

SlSimdMath::SlVector4 WeaponObject_Mine::CalcSurfaceNormal()
{
	SlSimdMath::SlVector4 normal(m_normal);
	if (m_pWeapon->m_pOwnerRacer == 0 || m_pWeapon->m_pOwnerRacer->m_driveMode != eDriveMode_Car)
	{
		normal = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 1.0f);
	}
	else
	{
		const SlSimdMath::SlVector4 down(-SlSimdMath::SlVec(normal));
		SlSimdMath::SlVector4 point(m_position);
		SlSimdMath::SlVector4 hitNormal;
		const SlSimdMath::SlVector4 length(SlSimdMath::SimdFloat(8.0f));
		const SlSimdMath::SlVector4 offset(SlSimdMath::SimdFloat(-3.0f));
		if (m_pWeapon->GetSurfacePoint(m_position, down, length, offset, point, hitNormal) != 0)
		{
			normal = hitNormal;
		}
	}
	m_normal = normal;
	return normal;
}

SlSimdMath::SlVector4 WeaponObject_Mine::CalcSurfacePoint(const SlSimdMath::SlVector4& position)
{
	const Racer* const owner = m_pWeapon->m_pOwnerRacer;
	SlSimdMath::SlVec normal;
	if (owner != 0 && owner->m_driveMode == eDriveMode_Car)
	{
		normal = SlSimdMath::SlVec(m_normal);
	}
	else
	{
		normal = SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 1.0f, 0.0f));
	}
	SlSimdMath::SlVector4 down;
	(-normal).Store(down);
	SlSimdMath::SlVector4 point = SlSimdMath::SlVec(position);
	SlSimdMath::SlVector4 hitNormal;
	const SlSimdMath::SlVector4 length = SlSimdMath::SlVec(_mm_set_ss(8.0f));
	const SlSimdMath::SlVector4 offset = SlSimdMath::SlVec(_mm_set_ss(-3.0f));
	if (m_pWeapon->GetSurfacePoint(position, down, length, offset, point, hitNormal) != 0)
	{
		return point;
	}
	return position;
}

void WeaponObject_Mine::OnCollisionWithOwner()
{
	if (m_armed == 0)
	{
		m_ownerTouched = 1;
	}
}

int WeaponObject_Mine::IsWeaponFiringBackwards(unsigned int reversed, const WeaponSetup_Mine& setup)
{
	const unsigned int backwards = reversed != 0 ? setup.m_defaultAsForwardStick == 0
		: setup.m_defaultAsForwardStick;
	if (backwards != 0)
	{
		return setup.m_forwardStickFireForwards == 0;
	}
	return setup.m_backStickFireForwards == 0;
}

SlSimdMath::SlMatrix4 WeaponObject_Mine::GetTransform()
{
	return m_pWeapon->m_model;
}

int WeaponObject_Mine::GetDriverStatusAnim()
{
	return m_pSetup->m_driverStatusEffect;
}

float WeaponObject_Mine::GetDriverStatusDuration()
{
	return m_pSetup->m_driverStatusDuration;
}

// the water level one unit below the weapon (less the ground offset)
int WeaponObject_Mine::RepositionOnWater(SlSimdMath::SlVector4* position)
{
	const SlSimdMath::SlVector4 original = SlSimdMath::SlVec(*position);
	WaterSurfaceProperties water(1);
	const SlSimdMath::SlVector4 probe = SlSimdMath::SlVec(m_pWeapon->m_position) - SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f) - SlSimdMath::SlVec(m_groundOffset);
	if (Racer::GetWaterProperties3(probe, water) != 0)
	{
		SlSimdMath::SetY(SlSimdMath::SlVec(original), SlSimdMath::SlVec(water.m_surface)).Store(*position);
		return 1;
	}
	return 0;
}

// the point across the track from the position along the track's up axis, one radius each way
SlSimdMath::SlVector4 WeaponObject_Mine::LimitToTrackWidth(NavRacingLineLocation* location, const SlSimdMath::SlVector4& position)
{
	using namespace SlSimdMath;
	const SlVector4 unchanged = position;
	if (m_pWeapon == 0)
	{
		return SlVec(g_SlVector4_Zero);
	}
	SlVector4 up;
	location->GetTrackSide(&up);
	SlVector4 start = position;
	const SlVector4 radius = SlVec::Splat(m_pWeapon->m_hitRadius);
	start = SlVec(start) - SlVec(radius) * SlVec(up);
	const SlVector4 ray = SlVec::Splat(m_pWeapon->m_hitRadius * 2.0f) * SlVec(up);
	if (m_pWeapon->m_ray.RayCast(start, ray, CollisionTypes_World, 0, 1, 0.0f, CollisionMaterial_Wall) == 0)
	{
		return unchanged;
	}
	const SlCollisionRayCastResult* const result = m_pWeapon->m_ray.m_pResults;
	const float fraction = result->m_distance;
	const SlVec p(position);
	const float side = Dot3(SlVec(result->m_point) - p, SlVec(result->m_normal)).X();
	if (side < 0.0f ? fraction < 0.5f : fraction > 0.5f)
	{
		return SlVec::Splat(fraction) * SlVec(ray) + p;
	}
	return p - SlVec::Splat(1.0f - fraction) * SlVec(ray);
}

SlSimdMath::SlVector4 WeaponObject_Mine::CalculateSinMovementOffset(float time, float distance)
{
	const SlSimdMath::SlVector4 normal = CalcSurfaceNormal();
	const SlSimdMath::SlVector4 side = m_side;
	SlSimdMath::SlVector4 offset = m_pWeapon->m_sinMovement.CalculateSinMovementOffset(time, normal, side);
	offset = SlSimdMath::SlVec::Splat(distance) * normal + offset;
	m_groundOffset = offset;
	SlMatrix4_FromDirection(&m_pWeapon->m_model, side, normal, g_SlVector4_Origin);
	return offset;
}

void WeaponObject_Mine::SetupLaunchDirection(const SlSimdMath::SlVector4& direction)
{
	using namespace SlSimdMath;
	m_launchDirection = direction;
	if (m_dropped != 0)
	{
		// bit 2 of the launch deflector flags
		const bool dropped = (m_pWeapon->m_launchDeflector & WeaponLaunchProperties::kLaunchFlag_NoLauncher) != 0;
		SlVec(g_SlVector4_Zero).Store(m_launchDirection);
		if (!dropped)
		{
			Racer* const owner = m_pWeapon->m_pOwnerRacer;
			if (owner->IsDrifting() != 0)
			{
				const float angle = m_pSetup->m_objectSetup.m_driftLaunchAngle;
				m_launchDirection = WeaponHelpers::GetIdealFireDirection(*m_pWeapon->m_pOwnerRacer->GetPhysicsBody(), angle);
				Normalise4(SlVec(m_launchDirection)).Store(m_launchDirection);
			}
			else
			{
				m_launchDirection = m_pWeapon->m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform.row[2];
			}
		}
		(SlVec::Zero() - m_launchDirection).Store(m_launchDirection);
		m_backDirection = m_launchDirection;
	}
	m_direction = m_launchDirection;
}

void WeaponObject_Mine::Init_Mine(WeaponLaunchProperties* props, SlSimdMath::SlVector4* direction)
{
	using namespace SlSimdMath;
	m_pEffect = 0;
	if (props == 0)
	{
		return;
	}
	m_transform = props->m_vectorA;
	const SlBody* const body = m_pWeapon->m_pOwnerRacer->GetPhysicsBody();
	TransformPoint(SlVec(m_transform), body->m_shapeTransform).Store(m_pWeapon->m_position);
	const unsigned int fromOwner = (m_pWeapon->m_launchDeflector & WeaponLaunchProperties::kLaunchFlag_NoLauncher) == 0;
	SlVec(kMineUpW).Store(m_normal);
	if (fromOwner)
	{
		m_normal = m_pWeapon->m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform.row[1];
	}
	m_targetPoint = m_normal;
	if (fromOwner)
	{
		m_targetPoint = m_pWeapon->m_pOwnerRacer->GetEntity(eVehicleType_Current)->m_world.row[1];
	}
	SlVector4& start = m_pWeapon->m_position;
	const SlVector4 up = SlVec(kMineUp);
	(SlVec(start) - SlVec(up)).Store(start);
	Racer* owner = props->m_pRacer;
	const WeaponSetup_Mine* const setup = WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(props->m_type, props->m_surface, owner);
	m_pSetup = setup;
	if (fromOwner)
	{
		owner = m_pWeapon->m_pOwnerRacer;
		if (owner == 0)
		{
			return;
		}
		const RacerStats* const stats = owner->m_pRacerStats;
		int group = stats->m_currentLap;
		if (stats->m_beforeStartLine != 0)
		{
			group = group - 1;
		}
		m_state = group;
	}
	if (setup == 0)
	{
		return;
	}
	unsigned int backwards;
	if (static_cast<int>(m_pWeapon->m_launcherSlot) == 0)
	{
		backwards = setup->m_defaultAsForwardStick;
	}
	else
	{
		backwards = setup->m_defaultAsForwardStick == 0;
	}
	const int flag = backwards == 0 ? setup->m_backStickFireForwards : setup->m_forwardStickFireForwards;
	m_rearFired = 0;
	m_dropped = flag == 0;
	if (setup->m_rearFireProjectiles != 0)
	{
		m_rearFired = flag == 0;
		m_dropped = 0;
	}
	WeaponObject* weapon = m_pWeapon;
	if (m_dropped == 0)
	{
		InitialiseTargeting(props);
		const WeaponSetup_Mine* const forward = m_pSetup;
		m_scaleStart = forward->m_projStartScale;
		m_scaleEnd = forward->m_projModelScale;
		m_scale = forward->m_projStartScale;
		m_scaleTime = forward->m_projScaleUpTime;
		m_pWeapon->m_armTime = forward->m_fwdFireTimeToPrimed;
		m_pWeapon->m_armDelay = m_pSetup->m_fwdFireChargeUpDuration;
		m_pWeapon->m_dropBack = m_pSetup->m_fwdFireChargeUpOffsetDistance;
	}
	else
	{
		m_scaleStart = setup->m_startScale;
		m_scaleEnd = setup->m_modelScale;
		m_scale = setup->m_startScale;
		m_scaleTime = setup->m_scaleUpTime;
		weapon->m_armTime = setup->m_rearFireTimeToPrimed;
		m_pWeapon->m_armDelay = m_pSetup->m_rearFireChargeUpDuration;
		m_pWeapon->m_dropBack = m_pSetup->m_rearFireChargeUpOffsetDistance;
	}
	weapon = m_pWeapon;
	const WeaponSetup_Mine* current = m_pSetup;
	weapon->m_age = current->m_time;
	weapon->m_lifetime = weapon->m_age;
	weapon->m_hitRadius = m_dropped == 0 ? current->m_projHitRadius : current->m_hitRadius;
	weapon->m_hitRadius = m_dropped == 0 ? current->m_projHitRadius : current->m_hitRadius;
	weapon->m_modelScale = m_scale;
	weapon->m_defaultAsForwardStick = current->m_defaultAsForwardStick;
	weapon->m_unknownC0 = current->m_unknown3C;
	weapon->m_unknownC4 = current->m_unknown40;
	weapon->m_unknownC8 = current->m_unknown44;
	weapon->m_pAnimation = 0;
	m_innerTrackingRadius = current->m_innerTrackingRadius;
	m_pFacing = 0;
	m_outerTrackingRadius = current->m_outerTrackingRadius;
	m_homingStartDelay = current->m_homingStartDelay;
	m_reevaluateTimer = 0;
	m_reevaluateTargetTime = current->m_reevaluateTargetTime;
	m_hoverLow = current->m_rearInitialOffset;
	m_hoverHigh = current->m_rearFinalOffset;
	m_hoverTime = current->m_rearOffsetTime;
	m_acceleration = current->m_projAcceleration;
	m_maxSpeed = current->m_projMaxSpeed;
	SlVec(g_SlVector4_Zero).Store(m_groundOffset);
	m_hoverAge = 0.0f;
	m_age = 0.0f;
	m_stallTime = 0;
	SlVec::Splat(0.0f).Store(weapon->m_vector20);
	m_start = m_pWeapon->m_position;
	current = m_pSetup;
	SlVec(g_SlVector4_Zero).Store(m_velocity);
	m_homingAcceleration = current->m_homingAcceleration;
	m_topSpeed = current->m_homingMaxSpeed;
	m_deceleration = current->m_homingDeceleration;
	m_bounces = current->m_reflectOnCollision;
	m_damping = current->m_reflectRestitution;
	m_fallSpeed = 0.0f;
	m_maxBounces = current->m_reflectMaxBounces;
	m_bounceCount = 0;
	SetupLaunchDirection(*direction);
	weapon = m_pWeapon;
	m_armed = 1;
	m_savedArm = weapon->m_armTime;
	m_ownerTouched = 1;
	weapon->m_armTime = weapon->m_lifetime;
	m_armed = 0;
	if (m_dropped == 0)
	{
		m_speed = m_pSetup->m_projLaunchSpeed;
		if (fromOwner)
		{
			Racer* const thrower = m_pWeapon->m_pOwnerRacer;
			m_start = thrower->GetPhysPosition();
			const SlVec velocity = SlVec(m_pWeapon->m_pOwnerRacer->GetPhysicsBody()->m_velocity.m_linear);
			m_speed = Sqrt(Dot3(velocity, velocity)).X() + m_speed;
		}
	}
	else
	{
		m_speed = 0.0f;
	}
	if (m_dropped == 0 && m_rearFired != 0)
	{
		(-SlVec(m_launchDirection)).Store(m_launchDirection);
	}
	m_direction = m_launchDirection;
	m_side = m_launchDirection;
	m_waterPosition = m_start;
	m_firstStep = 0;
	m_pWeapon->m_collision.m_collides = 1;
	SlMatrix4& transform = m_pWeapon->m_model;
	SlVec(cXAxis).Store(transform.row[0]);
	transform.row[1] = up;
	SlVec(cZAxis).Store(transform.row[2]);
	SlVec(cWAxis).Store(transform.row[3]);
	if (fromOwner && m_pWeapon->m_pOwnerRacer != 0)
	{
		CopyMatrix(m_pWeapon->m_model, m_pWeapon->m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform);
	}
	weapon = m_pWeapon;
	weapon->m_model.row[3] = weapon->m_position;
	Racer* const racer = m_pWeapon->m_pOwnerRacer;
	if (!fromOwner || racer == 0)
	{
		FindRacingLineParams query;
		query.m_position = m_pWeapon->m_position;
		m_pWeapon->m_tracker.PickRandomSafeRacingLine(query);
	}
	else
	{
		m_pWeapon->PickRandomSafeRacingLineForDriveMode(racer->m_driveMode, 0);
	}
	m_pWeapon->m_tracker.UpdatePosition(m_pWeapon->m_position, 0);
	m_pWeapon->m_tracker.m_navObjectInfo.Setup(eNavObjectType_CameoAttacker, 2.0f, 0.0f, 200.0f, NavObjectInfo::kKind_Static | NavObjectInfo::kClass_High |
		NavObjectInfo::kFlag_Level1, 50.0f);
	const SlVec placed = SlVec(m_pWeapon->m_position);
	placed.Store(m_position);
	placed.Store(m_delta);
	m_unknownA0 = 0;
	m_unknownA4 = 0;
	m_unknownA8 = 1;
	m_travelLimit = m_pSetup->m_maxRange;
	m_travelled = 0.0f;
}

// the higher of the water and the ground; on water the normal is world up
void WeaponObject_Mine::RepositionOnSurface(SlSimdMath::SlVector4* position)
{
	SlSimdMath::SlVector4 water(*position);
	const int onWater = RepositionOnWater(&water);
	SlSimdMath::SlVector4 land(*position);
	const int onLand = RepositionOnLand(&land);
	if (onWater != 0 && (onLand == 0 || SlSimdMath::SlVec(water).Y() > SlSimdMath::SlVec(land).Y()))
	{
		(*position) = water;
		m_normal = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
		return;
	}
	(*position) = land;
}

void WeaponObject_Mine::UpdateTrackTarget(float dt, int mode)
{
	using namespace SlSimdMath;
	const unsigned int flags = m_pWeapon->m_launchDeflector;
	m_stallTime = 0.0f;
	m_pFacing = 0;
	m_reevaluateTimer = 0;
	const SlVec v = SlVec(m_velocity);
	const SlVec squared = Dot3(v, v);
	const SlVec n = SplatX(InvLength(Dot3(v, v)));
	float speed = (SlVec(squared) * n).X();
	const bool ownOrientation = (flags & WeaponLaunchProperties::kLaunchFlag_NoLauncher) == 0;
	(v * n).Store(m_velocity);
	if (speed > 0.0f)
	{
		speed = speed - m_deceleration * dt;
		float scale;
		if (speed < 0.0f)
		{
			scale = 0.0f;
		}
		else
		{
			scale = speed;
			if (m_topSpeed < speed)
			{
				scale = m_topSpeed;
			}
		}
		(SplatX(SlVec(_mm_load_ss(&scale))) * m_velocity).Store(m_velocity);
		m_velocity.W() = 1.0f;
		(SplatX(SlVec(_mm_load_ss(&dt))) * m_velocity + m_position).Store(m_position);
		m_position.W() = 1.0f;
		m_waterPosition = m_position;
	}
	const SlVector4 pushed = PushApartGroupMates(dt, m_waterPosition);
	m_waterPosition = pushed;
	m_position = pushed;
	if (mode == kMove_Track)
	{
		if (RaceHandler::m_eRaceType != eRaceType_Arena)
		{
			m_pWeapon->m_tracker.UpdatePosition(m_position, 0);
			NavRacingLineLocation location(m_pWeapon->m_tracker.m_location);
			const SlVector4 limited = CalcSurfacePoint(m_position);
			const SlVector4 surface = LimitToTrackWidth(&location, limited);
			m_position = surface;
		}
		else
		{
			RepositionOnSurface(&m_position);
		}
	}
	else if (mode == kMove_Water)
	{
		WaterSurfaceProperties water(1);
		const SlVector4 probe = SlVec(m_pWeapon->m_position) - SlVec(g_SlVector4_YAxis);
		if (Racer::GetWaterProperties3(probe, water) != 0)
		{
			SetY(SlVec(m_position), SlVec(water.m_surface)).Store(m_position);
		}
	}
	const SlVector4 normal = CalcSurfaceNormal();
	if (mode != kMove_Air)
	{
		const float ratio = m_hoverAge / m_hoverTime;
		float r;
		if (ratio < 0.0f)
		{
			r = 0.0f;
		}
		else
		{
			r = ratio > 1.0f ? 1.0f : ratio;
		}
		const float height = r * m_hoverHigh + m_hoverLow * (1.0f - r);
		SlVector4 offset = SlVec::Splat(height) * SlVec(normal);
		offset.W() = 1.0f;
		(SlVec(offset) + m_position).Store(m_position);
		m_position.W() = 1.0f;
		m_groundOffset = offset;
	}
	if (m_pFacing != 0)
	{
		const SlBody* const body = m_pFacing->GetPhysicsBody();
		SlVector4 delta = SlVec(body->m_shapeTransform.row[3]) - m_position;
		delta.W() = 1.0f;
		const float kEase = 6.3216f;  // a second (the original's tenth of the way an update)
		(SlVec::Splat(SeTickRate::FractionPerSecond(kEase, dt)) * (Normalise3(SlVec(delta)) - m_backDirection) + m_backDirection).Store(m_backDirection);
		SlMatrix4_FromDirection(&m_pWeapon->m_model, m_backDirection, normal, g_SlVector4_Origin);
	}
	m_pWeapon->m_position = m_position;
	if (ownOrientation)
	{
		const SlBody* const ownerBody = m_pWeapon->m_pOwnerRacer->GetPhysicsBody();
		SlMatrix4R m;
		SlVec(ownerBody->m_shapeTransform.row[0]).Store(m.row[0]);
		SlVec(ownerBody->m_shapeTransform.row[1]).Store(m.row[1]);
		SlVec(ownerBody->m_shapeTransform.row[2]).Store(m.row[2]);
		SlVec(ownerBody->m_shapeTransform.row[3]).Store(m.row[3]);
		SetW(SlVec(m_pWeapon->m_position), SlVec(m.row[3])).Store(m.row[3]);
		SlBody* const body = m_pWeapon->m_pPhysicsBody;
		body->SetWorldTransformInternal(m.AsMatrix4(), 1);
		CopyMatrix(body->m_previousTransform, body->m_bodyTransform);
		body->ResetConstraints();
	}
	m_pWeapon->m_model.row[3] = m_pWeapon->m_position;
}

// a mine hitting the track. Not yet armed (age below the arm delay): 1. Only wall contacts (4), or floor contacts (8)
// of a first launch, count (0 otherwise). Heading into the surface, a bouncing mine reflects its direction about the
// normal -- unless it has bounced its limit (-1 for none; then it dies) -- puts its weapon's body and matrix at its
// position in the body's orientation, loses speed (times the damping, at least 0.5 in the first 0.4 s), counts the
// bounce, plays the bounce sound, keeps its offset and moves a step along the new direction. A mine
// that does not bounce returns 0.
int WeaponObject_Mine::RessolveTrackCollisionInternal(const SlSimdMath::SlVector4& normal, unsigned int flags)
{
	WeaponObject* weapon = m_pWeapon;
	if (weapon->m_age0 < weapon->m_armDelay)
	{
		return 1;
	}
	if ((flags & CollisionMaterial_Wall) == 0 && (weapon->m_surfaceType != WeaponSurfaceTypes_Air || (flags & CollisionMaterial_PlaneWall) == 0))
	{
		return 0;
	}
	const SlSimdMath::SlVec n = SlSimdMath::SlVec(normal);
	if (SlSimdMath::Dot3(n, SlSimdMath::SlVec(m_direction)).X() > 0.0f)
	{
		return 1;
	}
	if (m_bounces == 0)
	{
		return 0;
	}
	if (m_maxBounces != -1 && m_maxBounces <= m_bounceCount)
	{
		weapon->SetKill(0);
		return 1;
	}
	{
		using namespace SlSimdMath;
		const SlVec d = SlVec(m_direction);
		(d - Dot3Splat(d, n) * n * SlVec(kTwoVector)).Store(m_direction);
	}
	m_direction.W() = 1.0f;
	const SlBody* const body = m_pWeapon->m_pPhysicsBody;
	SlSimdMath::SlMatrix4R m;
	SlSimdMath::SlVec(body->m_shapeTransform.row[0]).Store(m.row[0]);
	SlSimdMath::SlVec(body->m_shapeTransform.row[1]).Store(m.row[1]);
	SlSimdMath::SlVec(body->m_shapeTransform.row[2]).Store(m.row[2]);
	SlSimdMath::SlVec(body->m_shapeTransform.row[3]).Store(m.row[3]);
	SlSimdMath::SetW(SlSimdMath::SlVec(m_position), SlSimdMath::SlVec(m.row[3])).Store(m.row[3]);
	m_pWeapon->m_pPhysicsBody->ResetWorldTransform(m.AsMatrix4());
	m_pWeapon->SetModelMatrix(m.AsMatrix4());
	weapon = m_pWeapon;
	float damping;
	if (!(weapon->m_age0 <= 0.4f))
	{
		damping = m_damping;
	}
	else
	{
		const float least = 0.5f;
		damping = SlMax(m_damping, least);
	}
	++m_bounceCount;
	m_speed = damping * m_speed;
	weapon->PlaySound(kPlay_Extra_3, AudioNodesType_Weapon, 0, 1);
	m_delta = m_position;
	(SlSimdMath::SlVec(m_delta) - m_groundOffset).Store(m_delta);
	// one physics step's travel
	const float step = m_speed * SeTickRate::Dt();
	(SlSimdMath::SlVec::Splat(step) * m_direction + m_position).Store(m_position);
	m_position.W() = 1.0f;
	return 1;
}

// a mine launched from behind a wall: cast from the owner to the mine and resolve the hit
void WeaponObject_Mine::CheckForLaunchPastWall()
{
	if (m_pWeapon->m_pOwnerRacer == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4 from(m_pWeapon->m_pOwnerRacer->GetPhysPosition());
	const SlSimdMath::SlVector4 ray(SlSimdMath::SlVec(m_pWeapon->m_position) - SlSimdMath::SlVec(from));
	if (m_pWeapon->m_ray.RayCast(from, ray, CollisionTypes_World, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		const SlCollisionRayCastResult* const result = m_pWeapon->m_ray.m_pResults;
		const SlSimdMath::SlVector4 normal(result->m_normal);
		RessolveTrackCollisionInternal(normal, result->m_material[0]);
	}
}

// a free mine is kept on the surface and moved as on land (its body following the
// owner's orientation unless flagged 4); a tracking one floats -- held at the water height
// (then tracking), or falling under gravity with its body and matrix upright.
int WeaponObject_Mine::Update_Water(float dt, float distance)
{
	using namespace SlSimdMath;
	const bool dropped = (m_pWeapon->m_launchDeflector & WeaponLaunchProperties::kLaunchFlag_NoLauncher) != 0;
	if (m_dropped == 0)
	{
		RepositionOnSurface(&m_position);
		const SlVector4 offset = CalculateSinMovementOffset(m_age, distance);
		(SlVec(m_position) + SlVec(offset)).Store(m_position);
		m_position.W() = 1.0f;
		m_pWeapon->m_position = m_position;
		SlVector4& row = m_pWeapon->m_model.row[3];
		SetW(SlVec(m_position), SlVec(row)).Store(row);
		if (!dropped)
		{
			const SlBody* const ownerBody = m_pWeapon->m_pOwnerRacer->GetPhysicsBody();
			SlMatrix4R m;
			SlVec(ownerBody->m_shapeTransform.row[0]).Store(m.row[0]);
			SlVec(ownerBody->m_shapeTransform.row[1]).Store(m.row[1]);
			SlVec(ownerBody->m_shapeTransform.row[2]).Store(m.row[2]);
			SetW(SlVec(m_position), SlVec(ownerBody->m_shapeTransform.row[3])).Store(m.row[3]);
			m_pWeapon->m_pPhysicsBody->ResetWorldTransform(m.AsMatrix4());
		}
		return 0;
	}
	WaterSurfaceProperties water(1);
	const SlVector4 probe = SlVec(m_position) - SlVec(g_SlVector4_YAxis);
	if (Racer::GetWaterProperties3(probe, water) != 0)
	{
		m_fallSpeed = 0.0f;
		SetY(SlVec(m_position), SlVec(water.m_surface)).Store(m_position);
		m_waterPosition = m_position;
		UpdateTrackTarget(dt, kMove_Water);
	}
	else
	{
		const float kFallAcceleration = 9.8f;
		m_fallSpeed = dt * kFallAcceleration + m_fallSpeed;
		m_position.Y() = m_position.Y() - SeTickRate::MoveSpeed(m_fallSpeed, kFallAcceleration, dt) * dt;
		m_waterPosition = m_position;
		SlMatrix4R m;
		const SlVec w = SlVec(cWAxis);
		SlVec(cXAxis).Store(m.row[0]);
		SlVec(cYAxis).Store(m.row[1]);
		SlVec(cZAxis).Store(m.row[2]);
		SetW(SlVec(m_position), w).Store(m.row[3]);
		m_pWeapon->m_pPhysicsBody->ResetWorldTransform(m.AsMatrix4());
		CopyMatrix(m_pWeapon->m_model, m.AsMatrix4());
		m_pWeapon->m_position = m_position;
	}
	return 0;
}

int WeaponObject_Mine::Update_Land(float dt, float distance)
{
	using namespace SlSimdMath;
	const bool dropped = (m_pWeapon->m_launchDeflector & WeaponLaunchProperties::kLaunchFlag_NoLauncher) != 0;
	if (m_dropped == 0)
	{
		RepositionOnSurface(&m_position);
		const SlVector4 offset = CalculateSinMovementOffset(m_age, distance);
		(SlVec(m_position) + SlVec(offset)).Store(m_position);
		m_position.W() = 1.0f;
		m_pWeapon->m_position = m_position;
		SlVector4& row = m_pWeapon->m_model.row[3];
		SetW(SlVec(m_position), SlVec(row)).Store(row);
		if (!dropped)
		{
			const SlBody* const ownerBody = m_pWeapon->m_pOwnerRacer->GetPhysicsBody();
			SlMatrix4R m;
			SlVec(ownerBody->m_shapeTransform.row[0]).Store(m.row[0]);
			SlVec(ownerBody->m_shapeTransform.row[1]).Store(m.row[1]);
			SlVec(ownerBody->m_shapeTransform.row[2]).Store(m.row[2]);
			SetW(SlVec(m_position), SlVec(ownerBody->m_shapeTransform.row[3])).Store(m.row[3]);
			m_pWeapon->m_pPhysicsBody->ResetWorldTransform(m.AsMatrix4());
		}
		else
		{
			SlMatrix4R m;
			const SlVec w = SlVec(cWAxis);
			SlVec(cXAxis).Store(m.row[0]);
			SlVec(cYAxis).Store(m.row[1]);
			SlVec(cZAxis).Store(m.row[2]);
			SetW(SlVec(m_position), w).Store(m.row[3]);
			m_pWeapon->m_pPhysicsBody->ResetWorldTransform(m.AsMatrix4());
		}
	}
	else
	{
		UpdateTrackTarget(dt, kMove_Track);
	}
	return 0;
}

int WeaponObject_Mine::Update_Air(float dt, float distance)
{
	using namespace SlSimdMath;
	const bool dropped = (m_pWeapon->m_launchDeflector & WeaponLaunchProperties::kLaunchFlag_NoLauncher) != 0;
	if (m_dropped == 0)
	{
		const SlVector4 offset = CalculateSinMovementOffset(m_age, distance);
		(SlVec(offset) + m_position).Store(m_position);
		m_position.W() = 1.0f;
		m_pWeapon->m_position = m_position;
		SlVector4& row = m_pWeapon->m_model.row[3];
		SetW(SlVec(m_position), SlVec(row)).Store(row);
		if (!dropped)
		{
			const SlBody* const ownerBody = m_pWeapon->m_pOwnerRacer->GetPhysicsBody();
			SlMatrix4R m;
			SlVec(ownerBody->m_shapeTransform.row[0]).Store(m.row[0]);
			SlVec(ownerBody->m_shapeTransform.row[1]).Store(m.row[1]);
			SlVec(ownerBody->m_shapeTransform.row[2]).Store(m.row[2]);
			SetW(SlVec(m_position), SlVec(ownerBody->m_shapeTransform.row[3])).Store(m.row[3]);
			m_pWeapon->m_pPhysicsBody->ResetWorldTransform(m.AsMatrix4());
		}
	}
	else
	{
		UpdateTrackTarget(dt, kMove_Air);
	}
	return 0;
}

GameEffectAnimation* WeaponObject_Mine::CreateAnimEffect(WeaponObject* weapon)
{
	GameEffectAnimation* animation = 0;
	if (weapon == 0 || RaceHandler::m_pWorld == 0 || RaceHandler::m_pWorld->m_pWeaponManager->m_running == 0)
	{
		return 0;
	}
	animation = new (16) GameEffectAnimation();
	if (animation == 0)
	{
		return 0;
	}
	animation->Instance(g_ui_se_entity_pufferfish_Hash, 0);
	if (animation->m_pRoot != 0)
	{
		animation->AddAnimation(g_ui_se_anim_clip_pufferfish_weaponon_Hash, 0);
		animation->AddAnimation(g_ui_se_anim_clip_pufferfish_weaponidle_Hash, 1);
		animation->AddAnimation(g_ui_se_anim_clip_pufferfish_intoidle01_Hash, 0);
		animation->AddAnimation(g_ui_se_anim_clip_pufferfish_weaponidle02_Hash, 1);
		animation->AddAnimation(g_ui_se_anim_clip_pufferfish_weaponoff_Hash, 0);
		{
			// the model added as a child of the weapon effects parent
			const SePtr<SeGraphNode> child(animation->m_pRoot.Get());
			RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode->AddChildTail(child);
		}
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(animation);
		animation->Start(0.0f);
		unsigned int idle;
		if (m_dropped == 0)
		{
			animation->PlayAnimation(0, false);
			idle = 1;
		}
		else
		{
			animation->PlayAnimation(0, false);
			animation->PlayAnimation(2, true);
			idle = 3;
		}
		animation->PlayAnimation(idle, true);
		animation->m_options = GameEffectAnimation::kOption_KeepAlive;
	}
	UpdateEffect(animation, weapon);
	return animation;
}

void WeaponObject_Mine::UpdateEffect(GameEffectAnimation* animation, WeaponObject* weapon)
{
	SlSimdMath::SlMatrix4 matrix;
	CalculateScaleTransform(matrix, weapon);
	SeInstanceTransformNode* const node = animation->m_pRoot;
	if (node != 0)
	{
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		node->m_local = matrix;
		animation->m_pRoot->TraverseUpdateWorldTransforms(false);
	}
}

void WeaponObject_Mine::EndEffect(GameEffectAnimation* animation, int instant)
{
	if (animation == 0)
	{
		return;
	}
	if (m_dropped == 0)
	{
		const SePtr<SeNodeBase> stream(animation->GetAnimInstanceForStreamID(2).Get());
		SeInstanceNode* const node = static_cast<SeInstanceNode*>(stream.Get());
		if (node != 0)
		{
			node->m_speed = 2.0f;
		}
		animation->PlayAnimation(2, false);
		animation->PlayAnimation(4, true);
	}
	else
	{
		animation->PlayAnimation(4, false);
	}
	animation->m_linger = instant == 0 ? 5.0f : 0.016f;
}

// the drop puff on the owner's body and the glow that sits on the mine for its life
void WeaponObject_Mine::AddProjectileEffects()
{
	GameEffectsManager* const effects = RaceHandler::m_pWorld->m_pEffectsManager;
	GameEffectParticleSystem* const drop = static_cast<GameEffectParticleSystem*>(
		effects->GetFreeFromPool(GameEffectHash_PufferLaunch_01));
	Racer* const owner = m_pWeapon->m_pOwnerRacer;
	SeInstanceTransformNode* const body = owner == 0 ? 0 : owner->GetEntity(eVehicleType_Current);
	if (drop != 0 && body != 0)
	{
		drop->Reparent(body);
		drop->Restart();
		drop->SetParticleSystemWorldTransform(m_transform, 0);
		drop->Start(0.0f);
		drop->SetDuration(2.0f);
	}
	GameEffectParticleSystem* const glow = static_cast<GameEffectParticleSystem*>(
		RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_PufferBubbles_01));
	m_pEffect = glow;
	if (glow == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4R matrix;
	SlSimdMath::SlVec(SlSimdMath::cXAxis).Store(matrix.row[0]);
	SlSimdMath::SlVec(SlSimdMath::cYAxis).Store(matrix.row[1]);
	SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(matrix.row[2]);
	SlSimdMath::SetW(SlSimdMath::SlVec(m_pWeapon->m_position), SlSimdMath::SlVec(SlSimdMath::cWAxis)).Store(matrix.row[3]);
	glow->Reparent(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	m_pEffect->Restart();
	if (*m_pEffect->GetSystem() != 0)
	{
		SeInstanceTransformNode* const node = m_pEffect->GetSystem()->Get();
		SlSimdMath::CopyMatrix(node->m_local, matrix.AsMatrix4());
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
	}
	m_pEffect->m_pRacer = m_pWeapon->m_pOwnerRacer;
	m_pEffect->SetDuration(m_pWeapon->m_age);
	m_pEffect->Start(0.0f);
}

int WeaponObject_Mine::RessolveTrackCollision(const SlCollisionPoint* point, const SlCollisionObject*)
{
	const unsigned int flags = point->m_material[0];
	if (((flags & CollisionMaterial_PlaneWall) | CollisionMaterial_NoEffects) != 0 && (flags & CollisionMaterial_PassThrough) != 0)
	{
		return 1;
	}
	return RessolveTrackCollisionInternal(point->m_normal, flags);
}

// the clocks (hover age and age) and the growing scale (from its first value to its second over its third,
// into the weapon's scale); the sine distance fades in over the setup's value for a free mine. Once launched (the life
// past the homing end less the arm delay): a free mine targets forward, speeds up (by its rate per second, up to a
// limit), steps along its direction (keeping its previous position and side), checks for a launch past a wall on its
// first step and dies after its travel limit; a tracking mine still being released is pushed out ahead of its owner (at
// least 1 m/s, times 1.25) while the owner moves forward. Then the surface update of the launch's medium (water 2, land
// 0, air 1; when it returns non-zero the mine is done for the frame), the effect update and the particle system placed
// at the weapon. While still being launched the mine is held at the owner's launch point (the launch offset, dropped
// behind by an offset of the weapon, raised by the hover height for a tracking mine), facing the ideal fire direction
// when drifting, its weapon's body and matrix set (reversed for a tracking mine). The collision update ends the frame.
void WeaponObject_Mine::Update_Mine(float dt)
{
	using namespace SlSimdMath;
	const bool fromOwner = (m_pWeapon->m_launchDeflector & WeaponLaunchProperties::kLaunchFlag_NoLauncher) == 0;
	m_hoverAge = dt + m_hoverAge;
	m_age = dt + m_age;
	if (m_scaleEnd != m_scale)
	{
		float r = m_hoverAge / m_scaleTime;
		if (r > 1.0f)
		{
			r = 1.0f;
		}
		const float scale = (1.0f - r) * m_scaleStart + m_scaleEnd * r;
		m_scale = scale;
		m_pWeapon->m_modelScale = scale;
	}
	float distance = 0.0f;
	{
		const WeaponSetup_Mine* const setup = m_pSetup;
		if (m_dropped == 0 && setup->m_launchYBlendTime > 0.0f && m_age < setup->m_launchYBlendTime)
		{
			float r = m_age / setup->m_launchYBlendTime;
			r = r < 1.0f ? r : 1.0f;
			distance = r * 0.0f + setup->m_launchYOffset * (1.0f - r);
		}
	}
	WeaponObject* weapon = m_pWeapon;
	if (weapon->m_age > weapon->m_lifetime - weapon->m_armDelay)
	{
		m_age = 0.0f;
		if (fromOwner && weapon->m_pOwnerRacer != 0)
		{
			SlVector4 dir = SlVec(m_launchDirection);
			if (weapon->m_pOwnerRacer->IsDrifting() != 0)
			{
				const float angle = m_pSetup->m_objectSetup.m_driftLaunchAngle;
				const SlVector4 ideal =
					WeaponHelpers::GetIdealFireDirection(*m_pWeapon->m_pOwnerRacer->GetPhysicsBody(), angle);
				dir = Normalise3(SlVec(ideal));
				if (m_rearFired != 0)
				{
					dir = -SlVec(dir);
				}
			}
			float back = m_pWeapon->m_dropBack;
			if (m_dropped != 0)
			{
				dir = -SlVec(dir);
			}
			if (m_rearFired != 0)
			{
				back = -back;
			}
			m_backDirection = dir;
			m_launchDirection = dir;
			SlVec offset = SlVec(m_transform);
			if (m_dropped != 0)
			{
				offset = SlVec(0.0f, m_hoverLow, 0.0f, 0.0f) + offset;
			}
			SlVector4 o = SlVec(0.0f, 0.0f, back, 1.0f) + offset;
			o.W() = 1.0f;
			const SlBody* const ownerBody = m_pWeapon->m_pOwnerRacer->GetPhysicsBody();
			SlMatrix4R m;
			const SlVec r0 = SlVec(ownerBody->m_shapeTransform.row[0]);
			const SlVec r1 = SlVec(ownerBody->m_shapeTransform.row[1]);
			const SlVec r2 = SlVec(ownerBody->m_shapeTransform.row[2]);
			const SlVec r3 = SlVec(ownerBody->m_shapeTransform.row[3]);
			r0.Store(m.row[0]);
			r1.Store(m.row[1]);
			r2.Store(m.row[2]);
			SlVector4 p = (r3 + r2 * SplatZ(SlVec(o))) + (r1 * SplatY(SlVec(o)) + SplatX(SlVec(o)) * r0);
			SetW(SlVec(p), r3).Store(m.row[3]);
			m_side = dir;
			if (m_dropped != 0)
			{
				const int medium = m_pWeapon->m_surfaceType;
				if (medium == 0)
				{
					if (RaceHandler::m_eRaceType != eRaceType_Arena)
					{
						m_pWeapon->m_tracker.UpdatePosition(p, 0);
						NavRacingLineLocation location(m_pWeapon->m_tracker.m_location);
						o = CalcSurfacePoint(p);
						dir = LimitToTrackWidth(&location, o);
						p = SlVec(dir);
					}
					else
					{
						RepositionOnLand(&p);
					}
				}
				else if (medium == 2)
				{
					WaterSurfaceProperties water(1);
					o = SlVec(p) - SlVec(g_SlVector4_YAxis);
					if (Racer::GetWaterProperties3(o, water) != 0)
					{
						p = SetY(SlVec(p), SlVec(water.m_surface));
					}
				}
				o = CalcSurfaceNormal();
				if (m_pWeapon->m_surfaceType != WeaponSurfaceTypes_Air)
				{
					const float ratio = m_hoverAge / m_hoverTime;
					const float r = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
					const float height = r * m_hoverHigh + m_hoverLow * (1.0f - r);
					dir = SlVec::Splat(height);
					p = SlVec(dir) * SlVec(o) + SlVec(p);
					p.W() = 1.0f;
					m_groundOffset = o;
					SetW(SlVec(p), SlVec(m.row[3])).Store(m.row[3]);
				}
			}
			else
			{
				if (m_pWeapon->m_surfaceType != WeaponSurfaceTypes_Air)
				{
					RepositionOnSurface(&p);
				}
				o = CalculateSinMovementOffset(m_age, distance);
				p = SlVec(o) + SlVec(p);
				p.W() = 1.0f;
				SlVector4& row = m_pWeapon->m_model.row[3];
				SetW(SlVec(p), SlVec(row)).Store(row);
				CopyMatrix(m.AsMatrix4(), m_pWeapon->m_model);
			}
			if (m_dropped != 0)
			{
				(-SlVec(m.row[0])).Store(m.row[0]);
				(-SlVec(m.row[2])).Store(m.row[2]);
			}
			WeaponObject* const mine = m_pWeapon;
			mine->m_position = p;
			m_position = m_pWeapon->m_position;
			m_start = p;
			m_waterPosition = p;
			mine->m_pPhysicsBody->ResetWorldTransform(m.AsMatrix4());
			CopyMatrix(m_pWeapon->m_model, m.AsMatrix4());
		}
		UpdateEffect(m_pWeapon->m_pAnimation, m_pWeapon);
		SetupLaunchDirection(m_launchDirection);
	}
	else
	{
		if (m_dropped == 0)
		{
			if (m_ownerTouched == 0)
			{
				weapon->m_armTime = m_savedArm;
				m_armed = 1;
			}
			else
			{
				m_ownerTouched = 0;
			}
			if (m_pWeapon->m_age > 0.01f)
			{
				UpdateForwardTargeting(dt);
				float speed = m_acceleration * dt + m_speed;
				m_speed = speed;
				speed = speed < m_maxSpeed ? speed : m_maxSpeed;
				m_speed = speed;
				(SlVec(m_position) - m_groundOffset).Store(m_position);
				SlVector4 d = SlVec(m_position) - m_delta;
				d.W() = 0.0f;
				const SlVec n = SplatX(InvLength(Dot3(SlVec(d), SlVec(d))));
				if ((Dot3(SlVec(d), SlVec(d)) * n).X() > 0.0f && m_firstStep != 0)
				{
					(n * SlVec(d)).Store(m_side);
				}
				else
				{
					m_side = m_direction;
					m_firstStep = 1;
					CheckForLaunchPastWall();
				}
				m_delta = m_position;
				const float step = m_speed * dt;
				(SlVec::Splat(step) * m_direction + m_position).Store(m_position);
				m_position.W() = 1.0f;
				const float travelled = m_speed * dt + m_travelled;
				m_travelled = travelled;
				if (m_travelLimit < travelled)
				{
					m_pWeapon->SetKill(0);
				}
			}
		}
		else if (m_armed == 0)
		{
			if (m_ownerTouched == 0)
			{
				weapon->m_armTime = m_savedArm;
				m_armed = 1;
				m_ownerTouched = 0;
			}
			else
			{
				const SlVector4 velocity = SlVec(weapon->m_pOwnerRacer->GetPhysicsBody()->m_velocity.m_linear);
				const SlVector4 n = SplatX(InvLength(Dot3(SlVec(velocity), SlVec(velocity))));
				const float measured = (Dot3(SlVec(velocity), SlVec(velocity)) * SlVec(n)).X();
				const SlBody* const body = m_pWeapon->m_pOwnerRacer->GetPhysicsBody();
				const float forward = Dot3(SlVec(n) * SlVec(velocity), SlVec(body->m_shapeTransform.row[2])).X();
				if (forward < 0.0f || measured < 1.0f)
				{
					const float speed = measured > 1.0f ? measured : 1.0f;
					const float s = dt * speed * 1.25f;
					SlVector4& at = m_pWeapon->m_position;
					(SlVec::Splat(s) * m_launchDirection + at).Store(at);
					m_pWeapon->m_position.W() = 1.0f;
					const SlVec placed = SlVec(m_pWeapon->m_position);
					placed.Store(m_position);
					placed.Store(m_waterPosition);
					const SlBody* const own = m_pWeapon->m_pPhysicsBody;
					SlMatrix4R m;
					SlVec(own->m_shapeTransform.row[0]).Store(m.row[0]);
					SlVec(own->m_shapeTransform.row[1]).Store(m.row[1]);
					SlVec(own->m_shapeTransform.row[2]).Store(m.row[2]);
					SlVec(own->m_shapeTransform.row[3]).Store(m.row[3]);
					SetW(placed, SlVec(m.row[3])).Store(m.row[3]);
					m_pWeapon->m_pPhysicsBody->ResetWorldTransform(m.AsMatrix4());
				}
				m_ownerTouched = 0;
			}
		}
		else
		{
			(SlVec(m_position) - m_groundOffset).Store(m_position);
			m_position.W() = 1.0f;
		}
		const int medium = m_pWeapon->m_surfaceType;
		int done = 0;
		if (medium == 2)
		{
			done = Update_Water(dt, distance);
		}
		else if (medium == 0)
		{
			done = Update_Land(dt, distance);
		}
		else if (medium == 1)
		{
			done = Update_Air(dt, distance);
		}
		if (done != 0)
		{
			return;
		}
		UpdateEffect(m_pWeapon->m_pAnimation, m_pWeapon);
		GameEffectParticleSystem* const effect = m_pEffect;
		if (effect != 0 && *effect->GetSystem() != 0)
		{
			SlMatrix4R m;
			SlVec(cXAxis).Store(m.row[0]);
			SlVec(cYAxis).Store(m.row[1]);
			SlVec(cZAxis).Store(m.row[2]);
			SetW(SlVec(m_pWeapon->m_position), SlVec(cWAxis)).Store(m.row[3]);
			SeInstanceTransformNode* const node = m_pEffect->GetSystem()->Get();
			CopyMatrix(node->m_local, m.AsMatrix4());
			node->m_bLocalChanged = 1;
			node->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				CopyMatrix(node->m_initialMatrix, node->m_local);
			}
		}
	}
	UpdateCollision(dt);
}

void WeaponObject_Mine::AddEffects(const WeaponLaunchProperties&)
{
	if (m_pWeapon == 0)
	{
		return;
	}
	m_pWeapon->m_pAnimation = CreateAnimEffect(m_pWeapon);
	if (m_dropped == 0)
	{
		AddProjectileEffects();
	}
}
