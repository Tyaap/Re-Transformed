
#include "CameraManager.h"
#include "CollisionTypes.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "Race_GameTypeTrackBase.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "PursuitCamera.h"
#include "Race_GameType_PursuitVehicle.h"
#include "PursuitWeaponUI.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlInput/Common/SlKeyboard.h"
#include "Track.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "PursuitClassTuning.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "Libraries/Race/Source/Driver.h"
#include "WeaponType.h"
#include "Race_GameType_Pursuit.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "eRaceModeEvent.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <xmmintrin.h>
#include <new>
#include "SeCore/Common/SeTickRate.h"

class ZoneInfo;

// The tank of the pursuit (boss) mode. Its health is counted as damage taken against the round's total; the damage maps to
// one of the round's "health levels" (a count of them, and the current one), and each level has a cycle of attacks (a count
// per level; each entry has the attack type, whether the tank is exposed, a parameter and the exposed time). The position in
// the cycle, "exposed" and its remaining time, "shielded", and the death state are kept on the tank. The attack definitions of
// the round, and the three attack objects (barrier, mine, impulse) and the current one, are kept.

// Rounds, death and set-up. A round's record gives the exposed time and two speeds (kept in the mode's fields). The
// ammunition of the three weapons comes from the mode's class table (per class and round: the ammunition of the round) for
// the mode's round (round 0 past the third); the current weapon's count goes to one more member. Dying (once) starts the
// end camera, the 4 s death sequence and the mode's kill count.

namespace
{
	const unsigned int kNumClassRounds = 3;
	const float kDeathTimeLength = 4.0f;

	const double kExplodeTime = 3.5;
	const float kExplosionLength = 8.0f;
	const float kAngryTime = 4.0f;

	const float kNoVehicleSpeed = 10.0f;

	const unsigned int kNumAmmoLights = 10;
	const unsigned int kStartAmmo[3] = { 8, 3, 6 };
	const float kStartSpeedA = 60.0f;
	const float kStartSpeedB = 200.0f;

	const unsigned int kModeFlag_HoldBarriers = 2;
	const unsigned int kNumPatterns = 6;
	const unsigned int kPatternLanes = 5;
	const int kNumLanes = 4;

	const unsigned int kNumWeapons = 3;
	const float kCannonCooldownTime = 0.2f;

	const double kAccelerationScale = 10.0;
	const double kDecelerationFactor = 5.0;

	const unsigned int kLastSkillRound = 3;
	const float kMinZoneDistance = 2.0f;

	const float kTrackMiddle = 0.5f;

	const double kReloadDelay = 0.2f;
	const float kDefaultReloadTime = 2.0f;
	const float kPulsePeriod = 0.5f;
	const double kPulseScale = 20.0;
	const double kPulseBase = 0.5;
	const double kByteScale = 255.0;

	const float kAppearTime = 4.0f;

	const unsigned char kWeaponKeys[3] = { 0x50, 0x51, 0x4F };
	const unsigned char kFireKeys[4] = { 0x1D, 0x1B, 0x06, 0x19 };

	const unsigned int kAnyFlags = 0x280;
}

// The attacks. Each keeps the mode, its definition (one of the vehicle's attack records: the number of waves, the
// time between waves, how much of it the first wave skips, the impulse speed and accuracy, the mine track distance, the
// hits, the barrier offset), a clock, the interval and lead, the wave count and total, a row of the mode's patterns,
// "pick a random pattern" and four lanes given outright (the first below 0 means none). Without lanes, a wave uses
// pattern (wave % 6) or a random one of the row: six patterns of five lanes per row in the mode (mines and impulses
// from their own tables). UpdateFire returns true once the last wave is out. Barrier waves wait while the mode's flag 2
// is set. SetTrackDistanceMine and SetAccuracyImpulse are empty.

float g_PursuitVehicle_HurtMaxSpeed = 70.0f;  // 0x00BA8EEC

// The model follows the physics: the phantom's matrix scaled by the tank scale (1, the position row kept) goes to the model's
// trigger object; the position is kept and the tank's tracker follows it.

float g_PursuitVehicle_ModelScale = 1.0f;  // 0x00BA90BC (descriptive name)

bool Attack_Base::UpdateIdle(bool, float)
{
	return true;
}

void PursuitVehicle::GetBadNikCamera()
{
	using namespace SlSimdMath;
	if (m_pCamera == 0)
	{
		return;
	}
	SlVec(m_position).Store(&m_pCamera->m_position.X());
	Racer* leader = (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0) ? 0 : RaceHandler::m_ppCar[0];
	const int first = RaceHandler::m_pRacePositions[0].m_racer;
	if (first >= 0)
	{
		if (RaceHandler::m_ppCar == 0 || first >= RaceHandler::m_iNumCarsInRace)
		{
			return;
		}
		leader = RaceHandler::m_ppCar[first];
	}
	if (leader == 0)
	{
		return;
	}
	static const SlSimdConst::Vec4 kRaise = { { 0.0f, 5.0f, 0.0f, 0.0f } };
	static const SlSimdConst::Vec4 kTilt = { { 0.0f, -0.25f, 0.0f, 0.0f } };
	const SlVec heading = Normalise3(SlVec(m_velocity));
	SlVec(m_position).Store(&m_pCamera->m_position.X());
	(ConstantAt(&kRaise) + SlVec(m_pCamera->m_position)).Store(&m_pCamera->m_position.X());
	(SlVec(m_pCamera->m_position) - heading).Store(&m_pCamera->m_position.X());
	const SlVec look = SlVec::Splat(1.0f) * heading - ConstantAt(&kTilt);
	SlVec(m_pCamera->m_position).Store(&m_pCamera->m_lookAt.X());
	const SlVector4 looking = Normalise3(look);
	(SlVec(m_pCamera->m_lookAt) - SlVec(looking)).Store(&m_pCamera->m_lookAt.X());
	SlVector4 away = SlVec(m_pCamera->m_position);
	away = SlVec(away) - leader->GetPhysPosition();
	const float distanceSq = Dot3(SlVec(away), SlVec(away)).X();
	if (!(distanceSq < 150.0f))
	{
		return;
	}
	const float t = distanceSq / 150.0f;
	const SlVec blend = Normalise3(SlVec(looking)) * SlVec::Splat(t) + Normalise3(SlVec(away)) * SlVec::Splat(1.0f - t);
	const SlVec turn = Normalise3(blend);
	SlVec(m_pCamera->m_position).Store(&m_pCamera->m_lookAt.X());
	(SlVec(m_pCamera->m_lookAt) - turn).Store(&m_pCamera->m_lookAt.X());
}

bool PursuitVehicle::GetTrackBeyondVehicle(float distance, NavRacingLineLocation& location, SlSimdMath::SlVector4& position)
{
	if (this == 0)
	{
		return false;
	}
	float adjust = 0.0f;  // (unset in the original)
	GetPointDownRacingLine(distance, &location, &adjust, 0, 0);
	location.m_across = kTrackMiddle;
	const SlSimdMath::SlVector4& surface = location.LocalToWorldSurface()->m_position;
	position = surface;
	return true;
}

void PursuitVehicle::ResetAmmo()
{
	PursuitWeaponUI* const ui = m_pUI;
	if (ui == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < kNumAmmoLights; ++i)
	{
		if (i < m_currentAmmo)
		{
			m_pUI->UpdateAmmoTurnOn(i);
		}
		else
		{
			m_pUI->UpdateAmmoTurnOff(i);
		}
	}
}

void PursuitVehicle::ReloadWeapon()
{
	m_currentAmmo = m_ammo[m_currentWeapon];
	ResetAmmo();
	m_weaponState = kWeaponState_Reloading;
	m_pUI->ChangeWeapon(m_currentWeapon);
}

// one of the three weapons chosen: an empty weapon reloads instead; a new one takes its ammunition,
// is shown switching in the UI and the weapon timer is set to -1
void PursuitVehicle::SelectWeapon(unsigned int weapon)
{
	if (weapon >= kNumWeapons)
	{
		return;
	}
	if (m_weaponState == kWeaponState_Empty)
	{
		m_pUI->ReloadWeaponOff();
		ReloadWeapon();
		return;
	}
	if (m_currentWeapon == weapon)
	{
		return;
	}
	m_currentWeapon = weapon;
	m_currentAmmo = m_ammo[weapon];
	ResetAmmo();
	m_weaponState = kWeaponState_Switching;
	if (m_pUI != 0)
	{
		m_pUI->ChangeWeapon(weapon);
	}
	m_weaponTimer = -1.0f;
}

void PursuitVehicle::FirePressed(unsigned int cannon)
{
	if (m_weaponTimer >= 0.0f)
	{
		return;
	}
	PursuitWeaponUI* ui = m_pUI;
	if (ui != 0 && !ui->IsFireReloadFinished())
	{
		return;
	}
	if (m_weaponState != kWeaponState_Ready || m_currentAmmo == 0)
	{
		return;
	}
	if (!(m_cannonCooldowns[cannon] < 0.0f) || m_cannonRequests[cannon] != 0)
	{
		return;
	}
	m_cannonRequests[cannon] = 1;
	m_cannonCooldowns[cannon] = kCannonCooldownTime;
	--m_currentAmmo;
	ui = m_pUI;
	if (ui == 0)
	{
		return;
	}
	m_pUI->UpdateAmmoTurnOff(m_currentAmmo);
	if (m_currentAmmo == 0)
	{
		m_weaponState = kWeaponState_Empty;
		m_pUI->ReloadWeapon();
		return;
	}
	m_pUI->Fire(cannon);
}

void PursuitVehicle::SetUI(PursuitWeaponUI* ui)
{
	m_pUI = ui;
	if (ui != 0)
	{
		ui->m_pVehicle = this;
	}
}

void PursuitVehicle::ResetRoundInfo(unsigned int round)
{
	const PursuitRoundInfo& record = m_rounds[round];
	m_exposedTimeRound = record.m_exposedTime;
	m_exposedOn = PursuitAttackPhase_Waiting;
	m_exposedClear = 0;
	m_speedA = record.m_speedA;
	m_speedB = record.m_speedB;
	Race_GameTypePursuit* const mode = static_cast<Race_GameTypePursuit*>(RaceHandler::m_pGameType);
	if (mode != 0)
	{
		unsigned int modeRound = mode->m_vehicle.m_round;
		m_ammo[0] = g_Race_GameTypePursuit_ClassTables[mode->GetClass()][modeRound < kNumClassRounds ? modeRound : 0].m_ammoMine;
		modeRound = mode->m_vehicle.m_round;
		m_ammo[1] = g_Race_GameTypePursuit_ClassTables[mode->GetClass()][modeRound < kNumClassRounds ? modeRound : 0].m_ammoBarrier;
		modeRound = mode->m_vehicle.m_round;
		m_ammo[2] = g_Race_GameTypePursuit_ClassTables[mode->GetClass()][modeRound < kNumClassRounds ? modeRound : 0].m_ammoImpulse;
		m_currentAmmo = m_ammo[m_currentWeapon];
	}
	m_unknown2320 = 0;
}

void PursuitVehicle::KillTank()
{
	if (m_deathState != kDeath_Alive)
	{
		return;
	}
	Race_GameTypePursuit* const mode = m_pMode;
	mode->SetEndCamera();
	m_deathTime = kDeathTimeLength;
	m_deathState = kDeath_Dying;
	m_pMode->RegisterKillTank();
}

// an angle wrapped once into -pi .. pi
float NormRot(float angle)
{
	if (angle > kPi)
	{
		angle = angle - kTwoPi;
	}
	if (angle < -kPi)
	{
		return angle + kTwoPi;
	}
	return angle;
}

unsigned int PursuitVehicle::CalcBadnikHealthLevel()
{
	const unsigned int health = m_health;
	if (health == 0)  // not in the original: the test (a reset before the round's health is known gives 0 / 0, which has no level)
	{
		return 0;
	}
	float fraction = static_cast<float>(health - m_damage) / static_cast<float>(health);
	if (!(fraction < 0.0f))
	{
		if (fraction > 1.0f)
		{
			fraction = 1.0f;
		}
	}
	else
	{
		fraction = 0.0f;
	}
	const unsigned int numLevels = m_numLevels;
	unsigned int level = static_cast<unsigned int>(static_cast<float>(numLevels) * fraction);
	if (numLevels - 1 < level)
	{
		level = m_numLevels - 1;
	}
	return level;
}

float PursuitVehicle::ApplyAcceleration(float target, float scale, float fraction)
{
	const float difference = target - m_speed;
	if (fraction < 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction > 1.0f)
	{
		fraction = 1.0f;
	}
	float step = static_cast<float>(maxAcceleration / kAccelerationScale * fraction * scale);
	const float distance = fabsf(difference);
	if (distance < step)
	{
		step = distance;
	}
	if (difference < 0.0f)
	{
		return static_cast<float>(m_speed - step * kDecelerationFactor);
	}
	return step + m_speed;
}

float PursuitVehicle::GetZoneSpeed(float distance, ZoneInfo*, float dt)
{
	if (m_starting != 0)
	{
		if (m_speedB > distance)
		{
			m_speed = g_PursuitVehicle_HurtMaxSpeed;
			return g_PursuitVehicle_HurtMaxSpeed;
		}
		m_starting = 0;
	}
	if (distance < kMinZoneDistance)
	{
		m_speed = g_PursuitVehicle_HurtMaxSpeed;
		return g_PursuitVehicle_HurtMaxSpeed;
	}
	const unsigned int round = m_round;
	const unsigned int skillRound = round < kLastSkillRound ? round : kLastSkillRound;
	const float skill = m_rounds[skillRound].m_skill;
	const float targetDistance = m_rounds[round].m_targetDistance;
	if (distance < 0.0f)
	{
		distance = 0.0f;
	}
	float fraction = distance / targetDistance;
	if (fraction < 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction > 1.0f)
	{
		fraction = 1.0f;
	}
	float closeness = 1.0f - fraction;
	closeness = closeness * closeness;
	const float minSpeed = static_cast<float>(g_Race_GameTypePursuit_classMinSpeed / static_cast<double>(kMetresPerSecondToMph));
	float maxSpeed = static_cast<float>(g_Race_GameTypePursuit_classMaxSpeed / static_cast<double>(kMetresPerSecondToMph));
	if (m_hitFlashTime > 0.0f)
	{
		maxSpeed = m_hitScrubSpeedVal * maxSpeed;
	}
	float target = maxSpeed * closeness * skill + minSpeed;
	if (m_deathState != kDeath_Alive && m_deathTime <= kExplodeTime)
	{
		target = 0.0f;
	}
	const float speed = ApplyAcceleration(target, dt, skill);
	m_skill = skill;
	m_speed = speed;
	return speed;
}

float PursuitVehicle::GetPursuitSpeed(float dt)
{
	if (this != 0)
	{
		float distance = m_pMode->GetderezDistance(static_cast<unsigned int>(RaceHandler::m_pRacePositions[0].m_racer));
		if (distance < 0.0f)
		{
			distance = 0.0f;
		}
		return GetZoneSpeed(distance, 0, dt);
	}
	return kNoVehicleSpeed;
}

// The way to go at this speed: towards the middle of the track 10.5 ahead on the racing line (no vehicle, no way).
SlSimdMath::SlVector4 PursuitVehicle::GetPursuitVelocity(float speed)
{
	using namespace SlSimdMath;
	SlVector4 velocity = SlVec(g_SlVector4_Zero);
	if (this != 0)
	{
		NavRacingLineLocation location;
		float across;
		GetPointDownRacingLine(10.5f, &location, &across, 0, 0);
		SlVector4 point(location.GetPointOnCrossSection(0.5f, 0));
		SlVector4 side;
		SlVector4 dir;
		SlVector4 up;
		location.GetTrackUp(&side);
		location.GetTrackDir(&dir);
		location.GetTrackSide(&up);
		// (the second and third axes in this order: the names of GetTrackUp and GetTrackSide may be swapped)
		const SlMatrix4A frame = m_pMode->GetTrackIntersect(point, up, side, dir);
		velocity = Normalise3(SlVec(frame.r3) - SlVec(m_position)) * SlVec::Splat(speed);
	}
	return velocity;
}

void PursuitVehicle::StartRace()
{
	m_trigger.m_animation.PlayAnimation(1, false);
}

void PursuitVehicle::SetRoundFormation(unsigned int count, unsigned int level, unsigned int slot, unsigned int attack,
	unsigned int exposed, unsigned int param, float time)
{
	m_cycleCounts[level] = count;
	m_cycles[level][slot].m_attack = attack;
	m_cycles[level][slot].m_time = time;
	m_cycles[level][slot].m_exposed = exposed;
	m_cycles[level][slot].m_param = param;
}

Attack_Base* PursuitVehicle::ConstructAttack(unsigned int attack, unsigned int param)
{
	PursuitAttackDef* const definition = &m_attackDefs[m_round][attack];
	Attack_Base* object;
	switch (definition->m_kind)
	{
	case PursuitAttackDef::kKind_Barrier:
		object = &m_barrierAttack;
		break;
	case PursuitAttackDef::kKind_Impulse:
		object = &m_impulseAttack;
		break;
	default:
		object = &m_mineAttack;
		break;
	}
	m_pCurrentAttack = object;
	object->m_pDef = definition;
	m_pCurrentAttack->m_row = param & 3;
	return m_pCurrentAttack;
}

bool Attack_Mine::UpdateStart(bool, float)
{
	m_pMode->SetTrackDistanceMine(m_pDef->m_mineTrackDistance);
	return true;
}

bool Attack_Barrier::UpdateFire(bool start, float dt)
{
	bool finished = false;
	if (start)
	{
		const PursuitAttackDef* const def = m_pDef;
		m_clock = m_interval;
		m_wave = 0;
		m_numWaves = def->m_numWaves;
		m_interval = def->m_interval;
		m_lead = def->m_lead;
		m_clock = m_interval - m_lead;
		m_pMode->SetRandomOffsetBarrier(def->m_barrierOffset);
		m_pMode->SetBarrierHits(m_pDef->m_hits);
		return finished;
	}
	const float clock = m_clock + dt;
	m_clock = clock;
	if (clock >= m_interval && (m_pMode->m_vehicle.m_flags & kModeFlag_HoldBarriers) == 0)
	{
		++m_wave;
		m_clock = 0.0f;
		if (m_wave >= m_numWaves)
		{
			finished = true;
		}
		m_pMode->TriggerBarrierWave(dt);
	}
	return finished;
}

void PursuitVehicle::UpdateDeadTank(float dt)
{
	if (m_deathState == kDeath_Alive)
	{
		return;
	}
	RaceHandler::m_pWorld->m_pHUDManager->HideHudElements(0xFFFFFFFF);
	if (!(m_deathTime > 0.0f))
	{
		return;
	}
	const bool exploding = m_deathState == kDeath_Dying;
	const float left = m_deathTime - dt;
	m_deathTime = left;
	if (exploding && left <= kExplodeTime)
	{
		m_deathState = kDeath_Exploded;
		m_trigger.m_animation.PlayAnimation(0, false);
		m_pMode->InstanceParticlesParent(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_TANK_EXPLODE"), m_trigger.m_node.Get(), 0, kExplosionLength);
		SeAudio_Wwise_Event_InstanceNode* const sound = m_sound;
		if (sound != 0)
		{
			sound->PostEvent("Play_DestroyTank", 1);
		}
	}
	if (m_deathTime <= 0.0f)
	{
		m_pMode->ResetEndCamera();
		m_pMode->SendNetMessage_RaceModeEvent(0, eRaceModeEvent_GameWon, 1, 0);
	}
}

void PursuitVehicle::HitByWeapon(unsigned int)
{
	if (m_deathState != kDeath_Alive)
	{
		return;
	}
	if (m_shielded != 0)
	{
		m_sound->PostEvent("Play_Tank_Hit_NoDamage", 1);
		return;
	}

	if (m_exposed != 0)
	{
		m_damage += m_damagePerHitExposed;
	}
	else
	{
		m_damage += m_damagePerHit;
	}
	SeAudio_Wwise_Event_InstanceNode* const sound = m_sound;
	m_hitFlashTime = m_hitScrubSpeedTime;
	m_hitShake = 0.15f;
	m_speed = m_hitScrubSpeedVal * m_speed;
	sound->PostEvent("Play_Tank_Hit_Damage", 1);
	if (m_damage >= m_health)
	{
		KillTank();
	}
}

void PursuitVehicle::PickRandomSafeRacingLineForDriveMode(eDriveMode mode)
{
	FindRacingLineParams query;
	switch (mode)
	{
	case eDriveMode_Plane:
		query.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Plane;
		query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Car | Siff::NavData::NavRacingLine::eLineFlag_Boat |
			Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		break;
	case eDriveMode_Boat:
		query.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Boat;
		query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Car |
			Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		break;
	default:
		query.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Car;
		query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Boat |
			Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		break;
	}
	query.m_position = m_position;
	query.m_lineMaskPicked = query.m_lineMask;
	query.m_lineExcludeMaskPicked = query.m_lineExcludeMask;
	if (PickRandomSafeRacingLine(query) == 1)
	{
		return;
	}
	query.m_lineExcludeMaskPicked = kAnyFlags;
	query.m_lineExcludeMask = kAnyFlags;
	if (PickRandomSafeRacingLine(query) != 0)
	{
		return;
	}
	query.m_lineMaskPicked = 0xFFFFFFFFu;
	query.m_lineMask = 0xFFFFFFFFu;
	PickRandomSafeRacingLine(query);
}

void PursuitVehicle::SetPhysicsOrientation(SlSimdMath::SlVector4& rowC, SlSimdMath::SlVector4& rowB, SlSimdMath::SlVector4& rowA)
{
	SlBody* const phantom = m_pPhantom;
	if (phantom == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4R transform;
	SlSimdMath::SlMatrix4& matrix = transform.AsMatrix4();
	SlSimdMath::CopyMatrix(matrix, phantom->m_worldTransform);
	matrix.row[0] = rowA;
	matrix.row[1] = rowB;
	matrix.row[2] = rowC;
	phantom->SetWorldTransform(matrix);
}

void PursuitVehicle::SetObjectFromPhysics()
{
	using namespace SlSimdMath;
	const SlBody* const phantom = m_pPhantom;
	if (phantom == 0)
	{
		return;
	}
	SlMatrix4R matrix;
	CopyMatrix(matrix.AsMatrix4(), phantom->m_worldTransform);
	SlVec(matrix.row[3]).Store(m_position);
	if (matrix.row[3].w != 1.0f)
	{
		SlVec(matrix.row[3]).Store(m_position);
	}
	// the model scale: a scale matrix times the physics matrix
	const float scale = g_PursuitVehicle_ModelScale;
	const SlMatN product = MultiplyN(SlMatN(SlVec(scale, 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale, 0.0f, 0.0f),
		SlVec(0.0f, 0.0f, scale, 0.0f), SlVec(cWAxis)),
		matrix.AsMatrix4());
	product.Store(matrix);
	m_trigger.SetObjectMatrix(matrix.AsMatrix4());
	UpdatePosition(m_position, 0);
}

// steps the attack cycle of the current health level; returns the attack object to run, or 0
Attack_Base* PursuitVehicle::GetNextAttack()
{
	if (gPursuitDisableAttacks != 0)
	{
		return 0;
	}
	const unsigned int level = CalcBadnikHealthLevel();
	if (m_level != level)
	{
		m_level = level;
		m_cyclePos = 0;
	}
	if (m_cycleCounts[m_level] <= m_cyclePos)
	{
		m_cyclePos = 0;
	}

	const PursuitAttackCycle& entry = m_cycles[m_level][m_cyclePos];
	const unsigned int attack = entry.m_attack;
	const unsigned int param = entry.m_param;
	if (entry.m_exposed == 0)
	{
		m_exposed = 0;
		m_exposedTime = 0.0f;
	}
	else
	{
		m_exposedTime = attack == 3 ? entry.m_time : 1000.0f;
		m_exposed = 1;
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_HUD_Tank_Exposed", 0, 0);
	}
	++m_cyclePos;
	if (m_exposedTime > 0.0f && attack == 3)
	{
		return 0;
	}
	return ConstructAttack(attack, param);
}

bool PursuitVehicle::ShowAngry(float dt)
{
	if (m_shielded == 0)
	{
		m_shieldTime = kAngryTime;
		m_shielded = 1;
		SeAudio_Wwise_Event_InstanceNode* const sound = m_sound;
		if (sound != 0)
		{
			sound->PostEvent("Play_TankWepAlert", 1);
		}
		m_pMode->InstanceParticlesParent(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_TANK_ANGRY"), m_trigger.m_node.Get(), 0, kAngryTime);
	}
	if (m_shieldTime > 0.0f)
	{
		m_shieldTime = m_shieldTime - dt;
		return 1;
	}
	SeAudio_Wwise_Event_InstanceNode* const sound = m_sound;
	if (sound != 0)
	{
		sound->PostEvent("Stop_TankWepAlert", 1);
	}
	m_shielded = 0;
	return 0;
}

void PursuitVehicle::UpdateAttackTimer(float dt)
{
	Attack_Base* const attack = m_pCurrentAttack;
	m_pMode->UpdateRocketTarget(dt);
	m_pMode->UpdateMineTarget(dt);
	if (m_starting != 0 || m_deathState != kDeath_Alive)
	{
		return;
	}
	if (m_shielded != 0 || CalcBadnikHealthLevel() != m_level)
	{
		if (ShowAngry(dt) != 0)
		{
			return;
		}
		m_exposedOn = PursuitAttackPhase_Waiting;
		m_exposedTimeRound = 0.0f;
	}
	Attack_Base* next = 0;
	switch (m_exposedOn)
	{
	case PursuitAttackPhase_Waiting:
		if (m_dRCMode == 0)
		{
			if (m_exposedTimeRound > 0.0f)
			{
				m_exposedTimeRound = m_exposedTimeRound - dt;
			}
			if (!(m_exposedTimeRound <= 0.0f))
			{
				break;
			}
			next = GetNextAttack();
			if (next == 0)
			{
				m_exposedTimeRound = m_exposedTime;
				return;
			}
			next->m_lanes[0] = -1;
		}
		else
		{
			if (!(m_reloadClock >= kReloadDelay))
			{
				break;
			}
			m_reloadClock = 0.0f;
			m_weaponTimer = kDefaultReloadTime;
			{
				Race_GameTypePursuit* const mode = static_cast<Race_GameTypePursuit*>(RaceHandler::m_pGameType);
				switch (m_currentWeapon)
				{
				case kWPN_ROCKET:
				{
					const unsigned int round = mode->m_vehicle.m_round;
					m_weaponTimer = g_Race_GameTypePursuit_ClassTables[mode->GetClass()][round < kNumClassRounds ? round : 0].m_fireDelayMine;
					break;
				}
				case kWPN_ROCKET_ALT:
				{
					const unsigned int round = mode->m_vehicle.m_round;
					m_weaponTimer = g_Race_GameTypePursuit_ClassTables[mode->GetClass()][round < kNumClassRounds ? round : 0].m_fireDelayBarrier;
					break;
				}
				case kWPN_ARENA_ROCKET:
				{
					const unsigned int round = mode->m_vehicle.m_round;
					m_weaponTimer = g_Race_GameTypePursuit_ClassTables[mode->GetClass()][round < kNumClassRounds ? round : 0].m_fireDelayImpulse;
					break;
				}
				}
			}
			bool requested = false;
			for (unsigned int i = 0; i < 4; ++i)
			{
				if (m_cannonRequests[i] != 0)
				{
					requested = true;
					break;
				}
			}
			if (!requested)
			{
				break;
			}
			next = ConstructAttack(m_currentWeapon, 0);
			PursuitAttackDef* const def = next->m_pDef;
			def->m_numWaves = 1;
			next->m_random = 1;
			next->m_row = 4;
			next->m_pDef->m_interval = 0.0f;
			for (unsigned int i = 0; i < 4; ++i)
			{
				next->m_lanes[i] = static_cast<signed char>(m_cannonRequests[i]);
				m_cannonRequests[i] = 0;
			}
			PursuitWeaponUI* const ui = m_pUI;
			if (ui != 0)
			{
				ui->ReloadBlend(0, m_weaponTimer);
			}
		}
		next->UpdateStart(true, dt);
		m_exposedOn = PursuitAttackPhase_Starting;
		return;
	case PursuitAttackPhase_Starting:
		if (attack->UpdateStart(false, dt))
		{
			attack->UpdateFire(true, dt);
			m_exposedOn = PursuitAttackPhase_Firing;
		}
		return;
	case PursuitAttackPhase_Firing:
		if (attack->UpdateFire(false, dt))
		{
			attack->UpdateStop(true, dt);
			m_exposedOn = PursuitAttackPhase_Stopping;
		}
		return;
	case PursuitAttackPhase_Stopping:
		if (attack->UpdateStop(false, dt))
		{
			++m_exposedClear;
			m_exposedTimeRound = m_rounds[m_round].m_exposedTime;
			m_exposedClear = 0;
			m_exposedOn = PursuitAttackPhase_Waiting;
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				Racer* const racer = RaceHandler::GetCar(i);
				if (racer == 0 || racer->m_pursuitHit != 0)
				{
					continue;
				}
				racer->m_pursuitHit = 0;
				racer->HandleScoringMessage(HASH_Score_PursuitSurvivedwave, 0, 1);
			}
		}
		return;
	default:
		return;
	}
	if (attack != 0)
	{
		attack->UpdateIdle(true, dt);
	}
}

// the colour of the vehicle's level.
void PursuitVehicle::CalcBadnikColour(SlColourfRGBA& colour)
{
	colour = *reinterpret_cast<const SlColourfRGBA*>(&g_Pursuit_LevelColours[m_level]);
}

void PursuitVehicle::Init(Race_GameTypePursuit* mode)
{
	m_pMode = mode;
	m_mineAttack.m_pMode = mode;
	m_barrierAttack.m_pMode = mode;
	m_impulseAttack.m_pMode = mode;
	m_pCurrentAttack = 0;
	m_ownedNode = 0;
	ResetRoundInfo(0);
}

void PursuitVehicle::Reset()
{
	m_lookAhead = 20;
	m_targetWaypoint = static_cast<unsigned int>(-10);
	m_navObjectInfo.Setup(eNavObjectType_Racer, 1.5f, -5.0f, 300.0f, NavObjectInfo::kKind_SameLine | NavObjectInfo::kClass_High | NavObjectInfo::kFlag_Level1, 0.0f);
	m_exposedTime = 0.0f;
	m_fade = 0.0f;
	m_deathTime = 0.0f;
	m_unknown1F0 = 0.0f;
	m_damage = 0;
	m_exposed = 0;
	m_unknown200 = 1.0f;
	m_deathState = kDeath_Alive;
	m_velocity = g_SlVector4_Zero;
	m_unknown1FC = 0.0f;
	m_round = 0;
	m_hitFlashTime = 0.0f;
	m_exposedOn = PursuitAttackPhase_None;
	m_hitSkillModifier = 0.0f;
	m_exposedClear = 0;
	m_hitSkillTime = 0.0f;
	m_flags = 0;
	m_exposedTimeRound = 0.0f;
	m_unknown2314 = 0;
	m_speedA = kStartSpeedA;
	m_unknown2318 = 0;
	m_starting = 0;
	m_speedB = kStartSpeedB;
	m_shielded = 0;
	m_unknown2320 = 0;
	m_unknown2348 = 0;
	m_skill = 1.0f;
	m_pCamera = 0;
	m_level = 0;
	m_hitShake = 0.0f;
	m_yaw = 0.0f;
	ResetRoundInfo(0);
	SeNodeBase* const node = m_trigger.m_node.Get();
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	}
	m_starting = 1;
	m_currentWeapon = 0;
	for (unsigned int weapon = 0; weapon < kNumWeapons; ++weapon)
	{
		m_ammo[weapon] = kStartAmmo[weapon];
	}
	m_reloadClock = 0.0f;
	m_currentAmmo = m_ammo[0];
	m_weaponTimer = -1.0f;
	PursuitWeaponUI* const ui = m_pUI;
	if (ui != 0)
	{
		ResetAmmo();
		m_pUI->Reset();
	}
	m_weaponState = kWeaponState_Ready;
	m_cyclePos = 0;
	m_level = CalcBadnikHealthLevel();
}

void PursuitVehicle::UpdateBadNik(float dt)
{
	switch (m_weaponState)
	{
	case kWeaponState_Switching:
	case kWeaponState_Reloading:
		if (m_pUI != 0 && m_pUI->IsChangeWeaponFinished())
		{
			m_weaponState = kWeaponState_Ready;
			m_pUI->SetWeaponUsable(m_currentWeapon);
		}
		break;
	}
	PursuitWeaponUI* const ui = m_pUI;
	if (ui != 0)
	{
		ui->ReloadBlendUpdate(dt);
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		float& cooldown = m_cannonCooldowns[i];
		if (!(cooldown < 0.0f) || !(m_weaponTimer < 0.0f))
		{
			cooldown = cooldown - dt;
		}
	}
	const SlInputDeviceVector& keyboards = *g_pKeyboardDevices;
	const SlKeyboard* const keyboard = !keyboards.empty() ? static_cast<const SlKeyboard*>(keyboards[0]) : 0;
	if (keyboard != 0)
	{
		for (unsigned int weapon = 0; weapon < kNumWeapons; ++weapon)
		{
			if (keyboard->GetKeyPressed(0, kWeaponKeys[weapon]) == 0)
			{
				continue;
			}
			if (m_weaponState == kWeaponState_Empty)
			{
				m_pUI->ReloadWeaponOff();
				ReloadWeapon();
				continue;
			}
			if (m_currentWeapon == weapon)
			{
				continue;
			}
			m_currentWeapon = weapon;
			m_currentAmmo = m_ammo[weapon];
			ResetAmmo();
			m_weaponState = kWeaponState_Switching;
			PursuitWeaponUI* const current = m_pUI;
			if (current != 0)
			{
				current->ChangeWeapon(weapon);
			}
			m_weaponTimer = -1.0f;
		}
	}
	if (m_weaponTimer > 0.0f || 0.0f == m_weaponTimer)
	{
		m_weaponTimer = m_weaponTimer - dt;
	}
	else if (m_weaponState == kWeaponState_Ready && keyboard != 0)
	{
		for (unsigned int cannon = 0; cannon < 4; ++cannon)
		{
			if (keyboard->GetKeyPressed(0, kFireKeys[cannon]) != 0)
			{
				FirePressed(cannon);
			}
		}
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		if (m_cannonRequests[i] != 0)
		{
			m_reloadClock = dt + m_reloadClock;
			return;
		}
	}
}

// The vehicle's body, made once: a sphere of a metre's radius in a group, flying without gravity a metre
// above the vehicle at its velocity, damped in its turning only.
bool PursuitVehicle::CreatePhysicsBody()
{
	using namespace SlSimdMath;
	const unsigned int kCollidesWith = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_PursuitVehicle;

	if (m_pPhantom != 0)
	{
		return true;
	}
	SlMatrix4 transform;
	SlMat::Identity().Store(transform);
	m_pPhantom = SlPhysicsAllocator::Construct<SlBody>();
	if (m_pPhantom != 0)
	{
		SlCollShapeSphere* const sphere = new (16) SlCollShapeSphere();
		sphere->m_radius = 1.0f;
		sphere->m_collisionType = CollisionTypes_PursuitVehicle;
		sphere->m_collisionFlags = kCollidesWith;

		SlCollShapeGroup* const group = SlPhysicsAllocator::Construct<SlCollShapeGroup>();
		group->AddShape(transform, sphere);
		group->m_friction = 0.9f;
		group->m_collisionType = CollisionTypes_PursuitVehicle;
		group->m_collisionFlags = kCollidesWith;
		group->m_restitution = 0.1f;
		m_pPhantom->SetShape(group);
		m_pPhantom->SetActive(true);
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->AddDynamicBody(m_pPhantom);

		SetW(SlVec(m_position) + SlVec(cYAxis), SlVec(transform.row[3])).Store(transform.row[3]);
		m_pPhantom->ResetWorldTransform(transform);
		m_pPhantom->m_useGravity = 0;
		m_pPhantom->SetLinearVelocity(m_velocity);
		m_pPhantom->m_angularDamping = 0.9f;
		m_pPhantom->m_linearDamping = 0.0f;
		m_pPhantom->SetMass(100.0f);
		m_pPhantom->m_stateFlags |= SlBody::kState_Static;
		m_pPhantom->m_pShape->m_collisionFlags = CollisionTypes_Trigger;
	}
	return m_pPhantom != 0;
}

// The phantom takes the velocity (waking it once it moves). When it moves noticeably the tank
// turns with it: the rows of its orientation are the reverse of the velocity, the track side
// crossed with that, and the cross of the two (each normalised).
void PursuitVehicle::SetPhysicsVel(SlSimdMath::SlVector4& velocity)
{
	using namespace SlSimdMath;
	SlBody* const phantom = m_pPhantom;
	if (phantom == 0)
	{
		return;
	}
	phantom->SetLinearVelocity(velocity);
	const SlVec moving(velocity);
	const float speedSq = Dot3(moving, moving).X();
	if (speedSq > 0.0001f)
	{
		NavRacingLineLocation location = m_location;
		SlVector4 side;
		location.GetTrackUp(&side);
		const SlVec back = Xor(SlVec(velocity), SignMask());
		const SlVec across = Cross3(SlVec(side), back);
		const SlVec up = Cross3(back, across);
		SlVector4 rowB(Normalise3(up));
		SlVector4 rowA(Normalise3(across));
		SlVector4 rowC(Normalise3(back));
		SetPhysicsOrientation(rowC, rowB, rowA);
	}
}

bool Attack_Mine::UpdateFire(bool start, float dt)
{
	bool finished = false;
	if (start)
	{
		const PursuitAttackDef* const def = m_pDef;
		m_wave = 0;
		m_numWaves = def->m_numWaves;
		m_interval = def->m_interval;
		m_lead = def->m_lead;
		m_clock = m_interval - m_lead;
		m_pMode->SetMineHits(def->m_hits);
	}
	if (m_wave >= m_numWaves)
	{
		return true;
	}
	const float clock = m_clock + dt;
	m_clock = clock;
	if (!(m_interval <= clock))
	{
		return finished;
	}
	m_clock = 0.0f;
	signed char* const lanes = m_lanes;
	if (lanes[0] < 0)
	{
		unsigned int pattern = m_wave % kNumPatterns;
		if (m_random != 0)
		{
			pattern = RandGame.genrand_u32() % kNumPatterns;
		}
		for (unsigned int lane = 0; lane < kPatternLanes; ++lane)
		{
			Race_GameTypePursuit* const mode = m_pMode;
			if (mode->m_mineFormations[m_row][pattern][lane] != 0)
			{
				mode->TriggerMineWave(dt, lane);
			}
		}
	}
	else
	{
		for (int lane = 0; lane < kNumLanes; ++lane)
		{
			if (lanes[lane] != 0)
			{
				m_pMode->TriggerMineWave(dt, static_cast<unsigned int>(lane));
			}
			lanes[lane] = -1;
		}
	}
	++m_wave;
	if (m_wave >= m_numWaves)
	{
		finished = true;
	}
	return finished;
}

bool Attack_Impulse::UpdateFire(bool start, float dt)
{
	bool finished = false;
	if (start)
	{
		const PursuitAttackDef* const def = m_pDef;
		m_clock = 0.0f;
		m_wave = 0;
		m_numWaves = def->m_numWaves;
		m_interval = def->m_interval;
		m_lead = def->m_lead;
		m_clock = m_interval - m_lead;
		Race_GameTypePursuit::SetSpeedImpulse(def->m_impulseSpeed);
		m_pMode->SetHitsImpulse(m_pDef->m_hits);
		m_pMode->SetAccuracyImpulse(m_pDef->m_impulseAccuracy);
	}
	if (m_wave >= m_numWaves)
	{
		return true;
	}
	const float clock = m_clock + dt;
	m_clock = clock;
	if (!(m_interval <= clock))
	{
		return finished;
	}
	m_clock = 0.0f;
	signed char* const lanes = m_lanes;
	if (lanes[0] < 0)
	{
		unsigned int pattern = m_wave;
		if (m_random != 0)
		{
			pattern = RandGame.genrand_u32() % kNumPatterns;
		}
		pattern %= kNumPatterns;
		for (unsigned int lane = 0; lane < kPatternLanes; ++lane)
		{
			Race_GameTypePursuit* const mode = m_pMode;
			if (mode->m_impulseFormations[m_row][pattern][lane] != 0)
			{
				mode->TriggerImpulseWave(dt, lane);
			}
		}
	}
	else
	{
		for (int lane = 0; lane < kNumLanes; ++lane)
		{
			if (lanes[lane] != 0)
			{
				m_pMode->TriggerImpulseWave(dt, static_cast<unsigned int>(lane));
			}
			lanes[lane] = -1;
		}
	}
	++m_wave;
	if (m_wave >= m_numWaves)
	{
		finished = true;
	}
	return finished;
}

// The constructor: the tracker, the attacks, the trigger, no owned node or sound, at rest at the
// origin with speed 0.5, no phantom, DRC mode or UI.
PursuitVehicle::PursuitVehicle()
{
	m_unknown1F0 = 0.0f;
	m_speed = 0.5f;
	m_pPhantom = 0;
	m_position = g_SlVector4_Zero;
	m_dRCMode = 0;
	m_pUI = 0;
	// not in the original: the mode resets the vehicle, which works out its level from these, before the tuning sets them
	m_health = 0;
	m_numLevels = 0;
	m_sound = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
}

PursuitVehicle::~PursuitVehicle()
{
	if (m_pPhantom != 0)
	{
		unsigned int state = m_pPhantom->m_stateFlags;
		int visible = 0;
		if ((state & SlCollisionObjectBase::kState_Active) != 0)
		{
			state &= ~1u;
			m_pPhantom->m_stateFlags = state;
			if ((state & SlCollisionObjectBase::kState_KeepInBroadphase) != 0)
			{
				visible = 1;
			}
			m_pPhantom->UpdateSAPVisibility(visible);
		}
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(m_pPhantom);
		SlPhysicsAllocator::Destruct(m_pPhantom);
		m_pPhantom = 0;
	}
	m_ownedNode = static_cast<SeInstanceTransformNode*>(0);
	m_sound = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
}

void PursuitVehicle::UpdateTurret(float dt)
{
	if (m_deathState != kDeath_Alive || m_trigger.m_node.Get() == 0 || m_ownedNode.Get() == 0)
	{
		return;
	}
	const int first = RaceHandler::m_pRacePositions[0].m_racer;
	if (RaceHandler::m_ppCar == 0 || first < 0 || RaceHandler::m_iNumCarsInRace <= first)
	{
		return;
	}
	Racer* const leader = RaceHandler::m_ppCar[first];
	if (leader == 0)
	{
		return;
	}
	if (m_shielded == 0)
	{
		const SlSimdMath::SlMat inverse = SlSimdMath::Inverse(SlSimdMath::SlMat(&static_cast<SeInstanceTransformNode*>(m_trigger.m_node.Get())->m_world.row[0].X()));
		const SlSimdMath::SlVector4 local = SlSimdMath::TransformPoint(SlSimdMath::SlVec(leader->GetPhysPosition()), inverse);
		const float current = NormRot(m_yaw);
		const float wanted = static_cast<float>(atan2(local.X(), local.Z()));
		m_yaw = static_cast<float>(NormRot(wanted - current) * SeTickRate::Fraction(0.2f, SeTickRate::N()) + current); // per 60 Hz step (SeTickRate)
	}
	else
	{
		m_yaw = NormRot(dt * 8.0f + m_yaw);
	}
	SlSimdMath::SlMatrix4A turn;
	SlSimdMath::SlMat::IdentityRows().Store(turn);
	SlMatrix4_PreRotateY(&turn.AsMatrix4(), m_yaw * 0.5f);
	SeInstanceTransformNode* const node = m_ownedNode.Get();
	SlSimdMath::CopyMatrix(node->m_local, turn.AsMatrix4());
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_ownedNode.Get()->m_initialMatrix, m_ownedNode.Get()->m_local);
	}
}

void PursuitVehicle::UpdateAttackColour(float dt)
{
	SePtr<SeGraphNode> node(m_trigger.m_node.Get());
	if (node.Get() == 0)
	{
		return;
	}
	SlColourfRGBA colour;
	CalcBadnikColour(colour);
	if (m_hitShake > 0.0f)
	{
		m_hitShake = m_hitShake - dt;
		colour = *reinterpret_cast<const SlColourfRGBA*>(&g_Pursuit_HitColour);
	}
	if (m_shielded != 0)
	{
		float pulse = fmod(m_shieldTime, kPulsePeriod);
		pulse = static_cast<float>(pulse * kPulseScale + kPulseBase);
		colour = SlColourfRGBA(pulse, 0.0f, 0.0f, m_fade);
	}
	const float fade = dt + m_fade;
	m_fade = fade;
	if (fade > 1.0f)
	{
		m_fade = 1.0f;
	}
	colour[3] = m_fade;
	// not in the original: the fade in (1 a second) and the shield's pulse (down to its base as the shield time runs
	// out) drawn at the frame's time
	const float target[4] = { m_shielded != 0 ? static_cast<float>(kPulseBase) : colour[0], colour[1], colour[2], 1.0f };
	const float rate[4] = { m_shielded != 0 ? static_cast<float>(kPulseScale) : 0.0f, 0.0f, 0.0f, 1.0f };
	SeInstanceEntityNode::ColourMotion motion(target, rate);
	SeInstanceEntityNode::SetColourMul(node, colour, 1, 1);
	SlSimdMath::SlVector4 tint;
	tint.X() = colour[0];
	tint.Y() = colour[1];
	tint.Z() = colour[2];
	SlSimdMath::Normalise3(SlSimdMath::SlVec(tint)).Store(tint);
	colour[0] = tint.X();
	colour[1] = tint.Y();
	colour[2] = tint.Z();
	union
	{
		float asFloat;
		int asInt;
		unsigned char bytes[4];
	} message;
	message.asFloat = fade;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		message.bytes[0] = static_cast<unsigned char>(static_cast<int>(colour[0] * kByteScale));
		message.bytes[1] = static_cast<unsigned char>(static_cast<int>(colour[1] * kByteScale));
		message.bytes[2] = static_cast<unsigned char>(static_cast<int>(colour[2] * kByteScale));
		HUD::MsgParam param(message.asInt);
		if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse == 1 || m_pMode->FullScreenHud(i))
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_RGB, static_cast<unsigned int>(static_cast<int>(racer->m_view)), &param, 1);
		}
		else
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BADNIK_HEALTH_SET_RGB, static_cast<unsigned int>(static_cast<int>(racer->m_view)), &param, 1);
		}
	}
}

void PursuitVehicle::UpdateSound()
{
	if (m_sound.Get() != 0 || m_trigger.m_node.Get() == 0)
	{
		return;
	}
	SeAudio_Wwise_Event_DefinitionNode* const definition = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
	definition->m_environmental = 1;
	definition->m_simultaneousPlay = 1;
	SePtr<SeInstanceNode> instance = definition->Instance(0, m_trigger.m_node.Get(), 1);
	m_sound = SePtr<SeAudio_Wwise_Event_InstanceNode>(static_cast<SeAudio_Wwise_Event_InstanceNode*>(instance.Get()));
	SeAudio_Wwise_Event_InstanceNode* const sound = m_sound.Get();
	if (sound != 0)
	{
		sound->OnUpdate();
	}
}

void PursuitVehicle::Update(float dt)
{
	if (m_hitFlashTime > 0.0f)
	{
		m_hitFlashTime = m_hitFlashTime - dt;
	}
	if (m_hitSkillTime > 0.0f)
	{
		m_hitSkillTime = m_hitSkillTime - dt;
		m_hitSkillModifier = 0.0f;
	}
	if (m_exposed != 0 && m_exposedTime > 0.0f)
	{
		if (m_shielded != 0)
		{
			m_exposedTime = 0.0f;
		}
		const float left = m_exposedTime - dt;
		m_exposedTime = left;
		if (left <= 0.0f)
		{
			if (m_deathState == kDeath_Alive)
			{
				m_trigger.m_animation.PlayAnimation(4, false);
				m_trigger.m_animation.PlayAnimation(1, true);
				SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_HUD_Tank_Shielded", 0, 0);
			}
			m_exposed = 0;
		}
		else
		{
			if (m_deathState == kDeath_Alive)
			{
				m_trigger.m_animation.PlayAnimation(2, false);
				m_trigger.m_animation.PlayAnimation(3, true);
			}
		}
	}
	UpdateAttackTimer(dt);
	UpdateAttackColour(dt);
	UpdateDeadTank(dt);
	UpdateSound();
	SlSimdMath::SlVector4 velocity = GetPursuitVelocity(GetPursuitSpeed(dt));
	m_velocity = velocity;
	SetPhysicsVel(velocity);
}

bool PursuitVehicle::SetStartPos()
{
	m_fade = 0.0f;
	SlSimdMath::SlMatrix4R grid;
	if (!RaceHandler::m_pTrack->GenerateGridPosition(0, grid.AsMatrix4(), 0, 0, 0, 0))
	{
		return false;
	}
	Racer* const first = (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0) ? RaceHandler::m_ppCar[0] : 0;
	if (first == 0)  // not in the original: the test
	{
		return false;
	}
	SlSimdMath::SlVector4 position;
	position = first->GetPhysPosition();
	PickRandomSafeRacingLineForDriveMode(eDriveMode_Car);
	UpdatePosition(position, 0);
	NavRacingLineLocation location;
	float adjust = 0.0f;
	GetPointDownRacingLine(m_speedA, &location, &adjust, 0, 0);
	const SlSimdMath::SlVector4 start = location.GetPointOnCrossSection(kTrackMiddle, 0);
	position = start;
	position.W() = 1.0f;
	UpdatePosition(position, 0);
	SlBody* const phantom = m_pPhantom;
	if (phantom != 0)
	{
		SlSimdMath::SlMatrix4R transform;
		SlSimdMath::SlMatrix4& matrix = transform.AsMatrix4();
		matrix.row[0] = phantom->m_worldTransform.row[0];
		matrix.row[1] = phantom->m_worldTransform.row[1];
		matrix.row[2] = phantom->m_worldTransform.row[2];
		matrix.row[3] = position;
		phantom->SetWorldTransform(matrix);
		SetObjectFromPhysics();
		float colour[4];
		const SlSimdMath::SlVector4& levelColour = g_Pursuit_LevelColours[m_level];
		for (int i = 0; i < 4; ++i)
		{
			colour[i] = levelColour[i];
		}
		m_pMode->InstanceParticlesParent(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_TANK_APPEAR"),
			m_trigger.m_node.Get(), colour, kAppearTime);
	}
	m_position = position;
	UpdateSound();
	SeAudio_Wwise_Event_InstanceNode* const sound = m_sound;
	if (sound != 0)
	{
		sound->PostEvent("Play_TankEngine", 1);
	}
	SeNodeBase* const node = m_trigger.m_node.Get();
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	return true;
}
