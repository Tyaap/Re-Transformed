#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "WeaponObject_1stPlaceAttack.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "WeaponType.h"
#include "GameStringHashes.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "WeaponObject.h"
#include "Libraries/Race/Source/World.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/WeaponSetup_1stPlaceAttack.h"

#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "NavRacingLineRef.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "RaceHandler.h"
#include "WeaponHelpers.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "WeaponLaunchProperties.h"

#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "Libraries/Race/Source/SuMTRand.h"

#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "ScoringMoveService.h"
#include "Libraries/Race/Source/ServiceList.h"
#include <new>
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kPerHour = 0.00027777778f;

	const unsigned int kGridRows = 30;

	const unsigned int kCellsPerRow = 0x10;

	const float kGroundAlong = 5.5f;
	const float kWaterReach = 3.0f;
	const float kZero = 0.0f;
	const float kAirReach = 5.5f;

	const unsigned int kNumGrids = 4;
}

// zero-initialised data of this file (formerly mirrored from the executable)
unsigned int g_SeEntityFirstplaceattackModelHash = FnvHashString("assets/default/weapons/scenes/firstplaceattack_entity.mb:se_entity_firstplaceattack.model");                         // 0x00C4D29C
unsigned int g_SeAnimClipFirstplaceattackonAnimHash_2 = FnvHashString("assets/default/weapons/scenes/firstplaceattack_entity.mb:se_entity_firstplaceattack|se_animator_firstplaceattack|se_anim_stream_firstplaceattack|se_anim_clip_firstplaceattackon.anim");                    // 0x00C4D2A0
unsigned int g_SeAnimClipFirstplaceattackloopAnimHash_2 = FnvHashString("assets/default/weapons/scenes/firstplaceattack_entity.mb:se_entity_firstplaceattack|se_animator_firstplaceattack|se_anim_stream_firstplaceattack|se_anim_clip_firstplaceattackloop.anim");                  // 0x00C4D2A4
unsigned int g_SeAnimClipFirstplaceattackoffAnimHash_2 = FnvHashString("assets/default/weapons/scenes/firstplaceattack_entity.mb:se_entity_firstplaceattack|se_animator_firstplaceattack|se_anim_stream_firstplaceattack|se_anim_clip_firstplaceattackoff.anim");                   // 0x00C4D2A8

DropPatternsArray g_WeaponObject_1stPlaceAttack_DropPatterns;  // 0x00C4D2B0

void WeaponObject_1stPlaceAttack::Reset()
{
	m_pOwner = 0;
	m_pAnimation = 0;
	m_pBurst = 0;
	m_pSpawnEffect = 0;
	m_pTrail = 0;
	m_state = FirstPlaceAttackState_Moving;
	m_startValue = 1.5f;
	m_start = g_SlVector4_Zero;
	m_scale = 1.0f;
	m_pPatternGrid = 0;
	m_backwards = 0;
	m_flyAwayTime = 0.0f;
	m_rowCount = 10;
	m_flyAwaySpeed = 0.0f;
	m_changePending = 0;
	m_mineModelOffsetY = 0.0f;
	m_avoidSpeed = 0.0f;
	SlSimdMath::SlVec(g_SlVector4_Origin).Store(m_changeFrom);
	m_changeTo = kSurface_Land;
	m_mineCell = 0;
	m_mineRow = 0;
	m_pChangeGate = 0;
	m_avoidTime = 0.0f;
	m_avoidSize = 0.0f;
	SlSimdMath::SlVec(g_SlVector4_Origin).Store(m_avoidPoint);
	m_checkLines = 0;
	m_flyAwaySounds = 0;
}

void WeaponObject_1stPlaceAttack::RecheckLines()
{
	m_checkLines = 1;
}

int WeaponObject_1stPlaceAttack::RacingLinesDisabled()
{
	if (m_checkLines == 0)
	{
		return 0;
	}
	m_checkLines = 0;
	const WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return 0;
	}
	for (int i = 0; i != weapon->m_tracker.GetCurrentSeg()->m_pLink->m_numLines; ++i)
	{
		const Siff::NavData::NavRacingLine* const entry = weapon->m_tracker.GetCurrentSeg()->m_pLink->m_pLines[i].m_pLine;
		if ((static_cast<unsigned char>(entry->m_flags) & 0x80) == 0 && (entry->m_flags & 0x200) == 0)
		{
			return 0;
		}
	}
	return 1;
}

// The first-place attack only collides in its state 1.

bool WeaponObject_1stPlaceAttack::AllowCollision()
{
	return m_state == FirstPlaceAttackState_Swarming;
}

namespace
{
	void GetTrackOrientedPose(const SlSimdMath::SlVector4& position, const NavRacingLineLocation& location, SlSimdMath::SlMatrix4& pose)
	{
		SlSimdMath::SlVector4 back;
		location.GetTrackDir(&back);
		(-SlSimdMath::SlVec(back)).Store(back);
		SlSimdMath::SlVector4 up;
		SlSimdMath::SlVector4 across;
		location.GetTrackSide(&up);
		location.GetTrackUp(&across);
		SlSimdMath::SlMatrix4& m = pose;
		SlSimdMath::ClearW(SlSimdMath::SlVec(up)).Store(m.row[0]);
		SlSimdMath::ClearW(SlSimdMath::SlVec(across)).Store(m.row[1]);
		SlSimdMath::ClearW(SlSimdMath::SlVec(back)).Store(m.row[2]);
		SlSimdMath::SetW(SlSimdMath::SlVec(position), SlSimdMath::SlVec(SlSimdMath::cOne)).Store(m.row[3]);
	}
}

int WeaponObject_1stPlaceAttack::GetTargetSplinePoint(SlSimdMath::SlVector4& point)
{
	if (m_pWeapon == 0 || m_pWeapon->m_tracker.m_location.m_pLine == 0)
	{
		return 0;
	}
	float ahead = 20.0f;
	float along = 0.0f;
	NavRacingLineLocation location;
	if (m_backwards == 1)
	{
		ahead = -20.0f;
	}
	m_pWeapon->m_tracker.GetPointDownRacingLine(ahead, &location, &along, 0, 0);
	point = location.LocalToWorldSurface()->m_position;
	return 1;
}

void WeaponObject_1stPlaceAttack::SetToPosAboveWater(SlSimdMath::SlVector4& out, const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& normal)
{
	if (static_cast<int>(m_surfaceType) == kSurface_Air)
	{
		(SlSimdMath::SlVec(normal) * m_pWeapon->m_hitRadius + SlSimdMath::SlVec(point)).Store(out);
		return;
	}
	SlSimdMath::SetY(SlSimdMath::SlVec(out), SlSimdMath::SlVec(point)).Store(out);
}

void WeaponObject_1stPlaceAttack::SetToPosAboveGround(SlSimdMath::SlVector4& out, const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& normal)
{
	if (static_cast<int>(m_surfaceType) == kSurface_Air)
	{
		(SlSimdMath::SlVec(normal) * m_pWeapon->m_hitRadius + SlSimdMath::SlVec(point)).Store(out);
		return;
	}
	out = point;
}

int WeaponObject_1stPlaceAttack::HitGround(const SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& normal)
{
	using namespace SlSimdMath;
	const SlVector4 from = position;
	SlVector4 down;
	m_location.GetTrackUp(&down);
	down = Xor(SignMask(), SlSimdMath::SlVec(down));
	WeaponObject* const weapon = m_pWeapon;
	const SlVector4 along = SimdFloat(m_pWeapon->m_hitRadius * kGroundAlong);
	const SlVector4 back = SimdFloat(-m_pWeapon->m_hitRadius * 2.0f);
	if (weapon->GetSurfacePoint(from, down, along, back, point, normal) == 0)
	{
		return 0;
	}
	const SlVec d = SlVec(point) - position;
	// SIMD scalars (movss), compared on the x87 stack
	const SlVec dot = Dot3(SlVec(normal), d);
	const SlVec distance = Sqrt(Dot3(d, d));
	if (SlVec(_mm_load_ss(&m_pWeapon->m_hitRadius)).X() > distance.X())
	{
		return 1;
	}
	return SlVec(_mm_set_ss(1.0f)).X() < dot.X();
}

// WeaponObject_1stPlaceAttack::DropPatternsArray::GetPatternGrid: the grid already used for that
// racer and launch, else the first unused one (none when all four are in use)
int DropPatternsArray::GetPatternGrid(Racer* racer, unsigned int launch, DropPatternGrid** grid)  // 0x007EDC40
{
	DropPatternGrid* const grids = m_grids;
	*grid = 0;
	unsigned int index;
	for (index = 0; index < kNumGrids; ++index)
	{
		if (grids[index].m_pRacer == racer && grids[index].m_launch == launch)
		{
			break;
		}
	}
	if (index == kNumGrids)
	{
		for (index = 0; index < kNumGrids; ++index)
		{
			if (grids[index].m_useCount == 0)
			{
				break;
			}
		}
		if (index == kNumGrids)
		{
			return 0;
		}
	}
	DropPatternGrid* const entry = &grids[index];
	entry->m_pRacer = racer;
	entry->m_launch = launch;
	++entry->m_useCount;
	*grid = entry;
	return 1;
}

WeaponSetup_1stPlaceAttack* WeaponObject_1stPlaceAttack::GetSetup()
{
	return WeaponHelpers::GetWeaponSetupManager()->Get1stPlaceAttackSetup(static_cast<FirstPlaceAttackVarients>(m_backwards));
}

// its launch properties and racing line location, no target, reset
WeaponObject_1stPlaceAttack::WeaponObject_1stPlaceAttack()
{
	m_pWeapon = 0;
	Reset();
}

// the type is WeaponSetup_1stPlaceAttack::mineTrackTypes (an int here)
void WeaponObject_1stPlaceAttack::InitScales(int type)
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	weapon->m_hitRadius = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_mineRadius;
	const float scale = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_beeModelScale;
	m_scale = scale;
	m_pWeapon->m_modelScale = scale;
}

// within the avoiding distance of the point the weapon speeds up across the track (to
// the top speed), beyond it slows down (to a stop)
void WeaponObject_1stPlaceAttack::UpdateAvoidOwner(float time)
{
	using namespace SlSimdMath;
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	NavRacingLineLocation* const location = &weapon->m_tracker.m_location;
	const WeaponSetup_1stPlaceAttack* const setup = GetSetup();
	if (location == 0 || setup == 0)
	{
		return;
	}
	SlVector4 across;
	location->GetTrackUp(&across);
	const float avoidDistance = setup->m_surfaces[m_surfaceType].m_avoidYDist;
	const float distance = Sqrt(LengthSq3(SlVec(m_avoidPoint) - SlVec(weapon->m_position))).X();
	if (avoidDistance < distance)
	{
		m_avoidSpeed = -setup->m_surfaces[m_surfaceType].m_avoidDccn * kMphToMetresPerSecond * kPerHour + m_avoidSpeed;
		if (m_avoidSpeed < 0.0f)
		{
			m_avoidSpeed = 0.0f;
		}
	}
	else
	{
		const float top = setup->m_surfaces[m_surfaceType].m_avoidMaxSpeed * kMphToMetresPerSecond;
		m_avoidSpeed = setup->m_surfaces[m_surfaceType].m_avoidAccn * kMphToMetresPerSecond * kPerHour + m_avoidSpeed;
		if (top < m_avoidSpeed)
		{
			m_avoidSpeed = top;
		}
	}
	const float step = m_avoidSpeed * time;
	weapon->m_position = SlVec::Splat(step) * SlVec(across) + SlVec(weapon->m_position);
}

int WeaponObject_1stPlaceAttack::IsOwnerNearby()
{
	const WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0 || weapon->m_pOwnerRacer == 0)
	{
		return 0;
	}
	const float nearby = GetSetup()->m_surfaces[m_surfaceType].m_avoidTriggerDist;
	const SlSimdMath::SlVec position(m_pWeapon->m_pOwnerRacer->GetPhysPosition());
	const SlSimdMath::SlVec offset = position - SlSimdMath::SlVec(m_pWeapon->m_position);
	return SlSimdMath::Sqrt(SlSimdMath::LengthSq3(offset)).X() < nearby;
}

// the first time the fly away sounds (3 and 4) start; small enough, the fly away animation plays;
// the weapon speeds up across the track to its top speed
void WeaponObject_1stPlaceAttack::UpdateFlyAway(float time)
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	if (m_flyAwaySounds == 0)
	{
		weapon->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
		m_pWeapon->PlaySound(::kPlay_FadeAway, AudioNodesType_Weapon, 0, 1);
		m_flyAwaySounds = 1;
	}
	const float scale = m_pWeapon->m_age;
	if (scale <= GetSetup()->m_surfaces[m_surfaceType].m_flyAwayBeforeEndAnimOffTime)
	{
		m_pAnimation->PlayAnimation(2, true);
	}
	NavRacingLineLocation* const location = &m_pWeapon->m_tracker.m_location;
	const WeaponSetup_1stPlaceAttack* const setup = GetSetup();
	if (location == 0 || setup == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 across;
	location->GetTrackUp(&across);
	m_flyAwaySpeed = setup->m_surfaces[m_surfaceType].m_flyAwayAccn * kMphToMetresPerSecond * kPerHour + m_flyAwaySpeed;
	if (setup->m_surfaces[m_surfaceType].m_flyAwayMaxSpeed < m_flyAwaySpeed)
	{
		m_flyAwaySpeed = setup->m_surfaces[m_surfaceType].m_flyAwayMaxSpeed;
	}
	const float step = m_flyAwaySpeed * time;
	m_pWeapon->m_position =
		SlSimdMath::SlVec::Splat(step) * SlSimdMath::SlVec(across) + SlSimdMath::SlVec(m_pWeapon->m_position);
}

// GetMineLimits: for a row (1 .. the row count, counted back from the last) the record's row entry (0x30 bytes) gives
// the minimum and maximum distance and the velocity scale for the difficulty (difficulty 3, 2, 1, 0). InitLocationInfo
// puts the weapon's tracker at the position, keeps its location and moves it the distance (the setup's value when going
// backwards) down the racing line. The grid's Reset empties both row sets (16 cells each) and forgets the transform row
// (= -1, its listener too); SetTransformRow takes a new row / listener pair (0 when already taken) and empties the second
// set from that row. SetMaxCellsForRowAtDist sizes a row by the track width at that distance (cells of twice the
// record's value, at most 15). GetRandomYOffset: a random height between the record's low and high height (the weapon
// random state).
void WeaponObject_1stPlaceAttack::GetMineLimits(int type, unsigned int row, float* minimum, float* maximum, float* scale)
{
	if (row < 1 || row > m_rowCount)
	{
		return;
	}
	*minimum = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_rows[m_rowCount - row].m_minDistZ;
	*maximum = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_rows[m_rowCount - row].m_maxDistZ;
	const int difficulty = g_GameConfig.m_aiDifficulty;
	if (difficulty == 3)
	{
		*scale = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_rows[m_rowCount - row].m_timeToHitMineAllStar;
	}
	else if (difficulty == 2)
	{
		*scale = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_rows[m_rowCount - row].m_timeToHitMineA;
	}
	else if (difficulty == 1)
	{
		*scale = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_rows[m_rowCount - row].m_timeToHitMineB;
	}
	else if (difficulty == 0)
	{
		*scale = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_rows[m_rowCount - row].m_timeToHitMineC;
	}
}

void WeaponObject_1stPlaceAttack::Launch(Racer* owner, Racer* target, const SlSimdMath::SlVector4& position, unsigned int value, unsigned int variant,
	WeaponSurfaceTypes surface)
{
	WeaponLaunchProperties props;
	props.m_surface = surface;
	props.m_position = position;
	props.m_shots = variant != 0 ? 5 : 10;
	props.m_type = KWPN_1ST_PLACE_ATTACK;
	props.m_pRacer = owner;
	props.m_alternate = variant;
	props.m_launchGroup = value;
	unsigned int mode = kSurface_Land;
	if (owner != 0)
	{
		if (owner->m_driveMode == ::eDriveMode_Boat)
		{
			mode = kSurface_Water;
		}
		else if (owner->m_driveMode == ::eDriveMode_Plane)
		{
			mode = kSurface_Air;
		}
	}
	const WeaponSetup_1stPlaceAttack* const setup = WeaponHelpers::GetWeaponSetupManager()->Get1stPlaceAttackSetup(
		static_cast<FirstPlaceAttackVarients>(variant != 0));
	props.m_fireDelay = setup->m_surfaces[mode].m_fireDelay;
	props.m_flags = 2;
	if (target == 0)
	{
		target = owner;
	}
	if (target != 0)
	{
		props.m_targetIndex = target->m_index;
		if (owner != 0)
		{
			props.m_vectorB = target->GetLinVelocity();
			props.m_targetPosition = target->GetPhysPosition();
			props.m_direction = target->GetPhysicsBody()->m_shapeTransform.row[2];
		}
	}
	RaceHandler::m_pWorld->m_pWeaponManager->Launch(&props);
}

int WeaponObject_1stPlaceAttack::HitWater(const SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& point)
{
	using namespace SlSimdMath;
	WaterSurfaceProperties properties(1);
	SlVector4 probe = SlVec(position);
	float up = m_pWeapon->m_hitRadius;
	float reach = m_pWeapon->m_hitRadius * kWaterReach;
	if (static_cast<int>(m_surfaceType) == kSurface_Air)
	{
		up = m_pWeapon->m_hitRadius * kWaterReach;
		reach = m_pWeapon->m_hitRadius * kAirReach;
	}
	probe = SplatX(SlVec(_mm_load_ss(&up))) * SlVec(g_SlVector4_YAxis) + SlVec(probe);
	const SlVector4 height = SimdFloat(reach);
	if (Racer::GetWaterProperties(probe, SimdFloatArg(height), properties) != 0)
	{
		const SlVec surface = SlVec(properties.m_surface);
		const SlVec at = SlVec(position);
		const float above = (SplatY(surface) - SplatY(at)).X();
		if (m_pWeapon->m_hitRadius > above || SlVec(_mm_load_ss(&kZero)).X() < Dot3(surface - at, SlVec(properties.m_normal)).X())
		{
			surface.Store(point);
			return 1;
		}
	}
	return 0;
}

float WeaponObject_1stPlaceAttack::GetRowDistForClass()
{
	float distance = 0.0f;
	const int difficulty = g_GameConfig.m_aiDifficulty;
	if (difficulty == 3)
	{
		distance = GetSetup()->m_surfaces[m_surfaceType].m_rows[0].m_rowDistAllStar;
	}
	else if (difficulty == 2)
	{
		distance = GetSetup()->m_surfaces[m_surfaceType].m_rows[0].m_rowDistA;
	}
	else if (difficulty == 1)
	{
		distance = GetSetup()->m_surfaces[m_surfaceType].m_rows[0].m_rowDistB;
	}
	else if (difficulty == 0)
	{
		distance = GetSetup()->m_surfaces[m_surfaceType].m_rows[0].m_rowDistC;
	}
	return distance;
}

void WeaponObject_1stPlaceAttack::MarkInvalidCells(unsigned int row, unsigned int cell)
{
	if (m_pPatternGrid == 0)
	{
		return;
	}
	const DropPatternRow* const second = &m_pPatternGrid->m_transform[static_cast<int>(row) < 0x1D ? row : 0x1D];
	const unsigned int count = second != 0 ? second->m_cells : 0;
	if (count != 0)
	{
		int set = 0;
		unsigned int bit = 1;
		for (unsigned int i = 0; i < count; ++i)
		{
			if ((second->m_bits & bit) != 0)
			{
				++set;
			}
			bit = bit << 1 | bit >> 31;
		}
		if (set == 1)
		{
			for (unsigned int later = row + 1; later < kGridRows; ++later)
			{
				DropPatternRow* const cells = &m_pPatternGrid->m_invalid[static_cast<int>(later) < 0x1D ? later : 0x1D];
				if (cells != 0 && (&m_pPatternGrid->m_transform[static_cast<int>(later) < 0x1D ? later : 0x1D]) != 0)
				{
					for (unsigned int i = 0; i < cells->m_cells; ++i)
					{
						if (i >= 16)
						{
							break;
						}
						if (i < cells->m_cells)
						{
							cells->m_bits &= ~(1u << i);
						}
					}
				}
			}
		}
	}
	for (unsigned int r = row; r < row + 3; ++r)
	{
		DropPatternRow* const cells = &m_pPatternGrid->m_invalid[static_cast<int>(r) < 0x1D ? r : 0x1D];
		if (cells != 0 && cell < cells->m_cells)
		{
			cells->m_bits |= 1u << cell;
		}
	}
}

void WeaponObject_1stPlaceAttack::InitLocationInfo(const SlSimdMath::SlVector4& position, const SlSimdMath::SlSimdFloat& distance)
{
	if (m_pWeapon == 0)
	{
		return;
	}
	m_pWeapon->m_tracker.UpdatePosition(position, 0);
	NavRacingLineLocation& location = m_location;
	location = m_pWeapon->m_tracker.m_location;
	float offset = m_pWeapon->m_tracker.GetRacingLineOffset();
	SlSimdMath::SlSimdFloat along = distance;
	if (m_backwards == 1)
	{
		const WeaponSetup_1stPlaceAttack* const setup = WeaponHelpers::GetWeaponSetupManager()->Get1stPlaceAttackSetup(FirstPlaceAttackVarients_Rear);
		along.m_value = _mm_load_ss(&setup->m_surfaces[m_surfaceType].m_rearFireFixedDist);
	}
	m_pWeapon->m_tracker.GetPointDownRacingLine(_mm_cvtss_f32(along.m_value), &location, &offset, 0, 0);
	m_pWeapon->m_tracker.UpdatePosition(*reinterpret_cast<const  SlSimdMath::SlVector4*>(&location), 0);
}

// WeaponObject_1stPlaceAttack::DropPatternGrid::Reset
void DropPatternGrid::Reset()  // 0x007EE970
{
	m_pRacer = 0;
	m_launch = 0;
	m_useCount = 0;
	m_transformRow = -1;
	m_pListener = 0;
	for (unsigned int row = 0; row < kGridRows; ++row)
	{
		m_invalid[row].m_bits = 0;
		m_invalid[row].m_cells = kCellsPerRow;
		m_transform[row].m_bits = 0;
		m_transform[row].m_cells = kCellsPerRow;
	}
}

// WeaponObject_1stPlaceAttack::DropPatternsArray::ReturnPatternGrid: one of the four grids (0x1F4
// bytes each) is handed back; the last user resets it.
void DropPatternsArray::ReturnPatternGrid(DropPatternGrid* grid)  // 0x007EE9C0
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		if (&m_grids[i] == grid)
		{
			DropPatternGrid* const found = &m_grids[i];
			if (--found->m_useCount == 0)
			{
				found->Reset();
			}
			return;
		}
	}
}

// WeaponObject_1stPlaceAttack::DropPatternGrid::SetTransformRow
int DropPatternGrid::SetTransformRow(unsigned int row, TriggerPhantomCollisionListener* listener)  // 0x007EEA00
{
	DropPatternGrid* const grid = this;
	if (-1 < grid->m_transformRow && grid->m_pListener == listener)
	{
		return 0;
	}
	grid->m_transformRow = row;
	grid->m_pListener = listener;
	for (unsigned int r = row; r < kGridRows; ++r)
	{
		grid->m_transform[r].m_bits = 0;
		grid->m_transform[r].m_cells = 0;
		grid->m_transform[r].m_cells = kCellsPerRow;
	}
	return 1;
}

void WeaponObject_1stPlaceAttack::SetMaxCellsForRowAtDist(float distance, unsigned int row)
{
	NavRacingLineLocation location;
	float offset = 0.0f;
	m_pWeapon->m_tracker.GetPointDownRacingLine(distance, &location, &offset, 0, 0);
	const float cell = GetSetup()->m_surfaces[m_surfaceType].m_mineCellRadius;
	float cells = location.GetTrackWidth() / (cell + cell);
	if (!(cells < 0.0f))
	{
		if (cells > 16.0f)
		{
			cells = 16.0f;
		}
	}
	else
	{
		cells = 0.0f;
	}
	unsigned int count = static_cast<unsigned int>(cells);          // truncated
	if (count >= 0xF)
	{
		count = 0xF;
	}
	if (row >= 0x1D)
	{
		row = 0x1D;
	}
	DropPatternGrid* const grid = m_pPatternGrid;
	grid->m_invalid[row].m_cells = count;
	grid->m_transform[row].m_cells = count;
}

float WeaponObject_1stPlaceAttack::GetRandomYOffset(int type)
{
	const float low = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_rows[0].m_minRandYOffset;
	const float high = GetSetup()->m_surfaces[static_cast<unsigned int>(type)].m_rows[0].m_maxRandYOffset;
	return RandNet.genrand_f32(low, high);
}

SlSimdMath::SlVector4 WeaponObject_1stPlaceAttack::GetDistanceForwardBasedOnVelocity(WeaponLaunchProperties* props, int type, unsigned int row)
{
	using namespace SlSimdMath;
	if (props == 0)
	{
		return SlVec(_mm_set_ss(0.0f));
	}
	// the squared velocity is kept in the result's slot across the limits call
	SlSimdFloat distance;
	const SlVec velocity(props->m_vectorB);
	distance.m_value = (velocity * velocity).m;
	float minimum = 0.0f;
	float maximum = 0.0f;
	float scale = 1.0f;
	GetMineLimits(type, row, &minimum, &maximum, &scale);
	const __m128 squared = distance.m_value;
	const __m128 sum = _mm_add_ss(_mm_shuffle_ps(squared, squared, 0xAA), _mm_add_ss(_mm_shuffle_ps(squared, squared, 0x55), squared));
	const SlVec length = _mm_mul_ps(_mm_sqrt_ss(sum), _mm_set_ss(scale));
	distance.m_value = length.m;
	const SlVec lowest = _mm_set_ss(minimum);
	if (AllLess(SplatX(length), SplatX(lowest)))
	{
		distance.m_value = lowest.m;
	}
	else
	{
		const SlVec highest = _mm_set_ss(maximum);
		if (AllLess(SplatX(highest), SplatX(length)))
		{
			distance.m_value = highest.m;
		}
	}
	SlVector4 result;
	SlSimdMath::AsSimdFloat(result) = distance;
	return result;
}

int WeaponObject_1stPlaceAttack::FindValidCellOnRow(unsigned int row, unsigned int& cell, unsigned int& taken)
{
	if (m_pPatternGrid == 0)
	{
		return 0;
	}
	const DropPatternRow* const cells = &m_pPatternGrid->m_invalid[static_cast<int>(row) < 0x1D ? row : 0x1D];
	const DropPatternRow* const second = &m_pPatternGrid->m_transform[static_cast<int>(row) < 0x1D ? row : 0x1D];
	if (cells == 0 || second == 0)
	{
		return 0;
	}
	taken = 0;
	for (unsigned int i = 0; i < m_pPatternGrid->m_transform[static_cast<int>(row) < 0x1D ? row : 0x1D].m_cells; ++i)
	{
		if (i < second->m_cells && ((1u << i) & second->m_bits) != 0)
		{
			++taken;
		}
	}
	int used = 0;
	for (unsigned int i = 0; i < m_pPatternGrid->m_invalid[static_cast<int>(row) < 0x1D ? row : 0x1D].m_cells; ++i)
	{
		if (i < cells->m_cells && ((1u << i) & cells->m_bits) != 0)
		{
			++used;
		}
	}
	int free = static_cast<int>(m_pPatternGrid->m_transform[static_cast<int>(row) < 0x1D ? row : 0x1D].m_cells) - used;
	if (free <= 0)
	{
		return 0;
	}
	unsigned int value = RandNet.genrand_u32();
	int pick = static_cast<int>(value % static_cast<unsigned int>(free));
	for (unsigned int i = 0; i < m_pPatternGrid->m_invalid[static_cast<int>(row) < 0x1D ? row : 0x1D].m_cells; ++i)
	{
		if ((cells->m_cells <= i || ((1u << i) & cells->m_bits) == 0) && --pick < 0)
		{
			cell = i;
			return 1;
		}
	}
	return 0;
}

float WeaponObject_1stPlaceAttack::GetTotalDistForRow(unsigned int row)
{
	const float width = GetSetup()->m_surfaces[m_surfaceType].m_mineCellRadius;
	float distance = GetRowDistForClass();
	const float minimum = width + width;
	distance = minimum > distance ? minimum : distance;
	const float offset = static_cast<float>(row) * distance;
	return offset + width;
}

SlSimdMath::SlVector4 WeaponObject_1stPlaceAttack::CalcWorldPosForCell(unsigned int row, unsigned int cell)
{
	SlSimdMath::SlVector4 result;
	if (m_pWeapon == 0)
	{
		return g_SlVector4_Zero;
	}
	const float width = GetSetup()->m_surfaces[m_surfaceType].m_mineCellRadius;
	float along = GetTotalDistForRow(row);
	if (m_backwards == 1)
	{
		along = along * -1.0f;
	}
	NavRacingLineLocation& location = m_location;
	float offset;
	m_pWeapon->m_tracker.GetPointDownRacingLine(along, &location, &offset, 0, 0);
	const float side = location.GetTrackWidth();
	const float spread = static_cast<float>(cell) * (width + width);
	const float edge = width + spread;
	const float across = edge / side;
	const float clamped = across < 0.0f ? 0.0f : (across > 1.0f ? 1.0f : across);
	m_location.m_across = clamped;
	const SlSimdMath::SlVector4 point = location.LocalToWorldSurface()->m_position;
	if (m_properties.m_launcher == 1 && m_pOwner != 0)
	{
		ScoringMoveService* const scoring =
			static_cast<ScoringMoveService*>(m_pOwner->m_services.GetService(ServiceHash_SCORINGMOVESERVICE));
		if (scoring != 0)
		{
			NavRacingLineTracker tracker;
			tracker.UpdatePosition(point, 0);
			scoring->SetPositionOfLastBee(tracker.GetTrackDist(), m_pWeapon->m_pOwnerRacer->m_index);
		}
	}
	result = point;
	result.W() = 1.0f;
	return result;
}

void WeaponObject_1stPlaceAttack::UpdateLandWaterPosition(SlSimdMath::SlVector4& position)
{
	if (m_pWeapon == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 up;
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(up);
	SlSimdMath::SlVector4 ground;
	SlSimdMath::SlVector4 groundNormal;
	const int onGround = HitGround(position, ground, groundNormal);
	SlSimdMath::SlVector4 water;
	if (HitWater(position, water) == 0)
	{
		if (onGround != 0)
		{
			SetToPosAboveGround(position, ground, groundNormal);
		}
		return;
	}
	// the higher of the two surfaces
	if (onGround == 0 || SlSimdMath::SlVec(water).Y() > SlSimdMath::SlVec(ground).Y())
	{
		SetToPosAboveWater(position, water, up);
		return;
	}
	SetToPosAboveGround(position, ground, groundNormal);
}

// WeaponObject_1stPlaceAttack::DropPatternsArray::DropPatternsArray: four grids of 500 bytes, each
// with its two row sets constructed empty ({0, 0}, 8 bytes, 30 of each) and then reset
DropPatternsArray::DropPatternsArray()  // 0x007EF260
{
}

void WeaponObject_1stPlaceAttack::InitGridPattern()
{
	if (m_properties.m_launcher != static_cast<int>(m_rowCount) || m_pPatternGrid == 0)
	{
		return;
	}
	for (unsigned int row = 0; row < kGridRows; ++row)
	{
		SetMaxCellsForRowAtDist(GetTotalDistForRow(row), row);
	}
}

void WeaponObject_1stPlaceAttack::UpdateCollision()
{
	using namespace SlSimdMath;
	if (m_pWeapon == 0)
	{
		return;
	}
	const float& height = GetSetup()->m_surfaces[m_surfaceType].m_mineCollisionYScale;
	SlMatrix4R box;
	SlVec(cXAxis).Store(box.row[0]);
	SlVec(_mm_setr_ps(0.0f, height, 0.0f, 0.0f)).Store(box.row[1]);
	SlVec(cZAxis).Store(box.row[2]);
	SlVec(cWAxis).Store(box.row[3]);
	// set only when there is a node (the original passes it unset otherwise)
	SlVector4 origin;
	const GameEffect* const animation = m_pAnimation;
	if (animation != 0 && static_cast<const GameEffectAnimation*>(animation)->m_pRoot.Get() != 0)
	{
		SeInstanceTransformNode* const node = static_cast<const GameEffectAnimation*>(animation)->m_pRoot.Get();
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		const SlMatrix4* const m = &node->m_local;
		if (m != 0)
		{
			origin = SlVec(m->row[3]);
			MultiplyN(SlMatN(SlVec(box.row[0]), SlVec(box.row[1]), SlVec(box.row[2]), SlVec(box.row[3])), *m).Store(box);
		}
		const float raise = GetSetup()->m_surfaces[m_surfaceType].m_mineCollisionYOffset;
		(SlVec::Splat(raise) * m->row[1] + m_pWeapon->m_position).Store(box.row[3]);
	}
	m_pWeapon->CheckCollision(0, origin, &box.AsMatrix4());
}

void WeaponObject_1stPlaceAttack::Destroy(unsigned int quiet)
{
	if (m_pWeapon == 0)
	{
		return;
	}
	if (m_pPatternGrid != 0)
	{
		g_WeaponObject_1stPlaceAttack_DropPatterns.ReturnPatternGrid(m_pPatternGrid);
	}
	if (m_pAnimation != 0)
	{
		RaceHandler::m_pWorld->m_pEffectsManager->RemoveGameEffect(m_pAnimation);
		m_pAnimation = 0;
	}
	if (m_pBurst != 0)
	{
		if (quiet == 0 && *m_pBurst->GetSystem() != 0 && (*m_pBurst->GetSystem())->m_pSystem != 0)
		{
			SlSimdMath::SlMatrix4 matrix;
			SlSimdMath::SlVec(SlSimdMath::cXAxis).Store(matrix.row[0]);
			SlSimdMath::SlVec(SlSimdMath::cYAxis).Store(matrix.row[1]);
			SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(matrix.row[2]);
			matrix.row[3] = m_pWeapon->m_position;
			SeInstanceTransformNode* const node = m_pBurst->GetSystem()->Get();
			node->SignalDirty();
			node->m_bLocalChanged = 1;
			SlSimdMath::CopyMatrix(node->m_local, matrix);
			m_pBurst->SetSystemActive(m_pBurst->GetSystem()->Get(), true);
			(*m_pBurst->GetSystem())->m_pSystem->Trigger();
		}
		m_pBurst = 0;
	}
	if (m_pTrail != 0 && *m_pTrail->GetSystem() != 0 && (*m_pTrail->GetSystem())->m_pSystem != 0)
	{
		m_pTrail->SetDuration(0.016f);
		m_pTrail = 0;
	}
	m_pWeapon = 0;
}

// The attack's effects, while the weapons run: under the weapon effects node, placed by the
// weapon's model scale at its position: the trail (0xDFAB4281) lasting the weapon's age and its
// particles triggered, then the spawn (0x5137F82C) and burst (0x1D15C29C) effects made
// inactive and lasting for ever; then the weapon's audio at its position and sounds 0 and 2.
void WeaponObject_1stPlaceAttack::AddEffects()
{
	if (RaceHandler::m_pWorld->m_pWeaponManager->m_running == 0 || m_pWeapon == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4A transformRows;
	SlSimdMath::SlMat::IdentityRows().Store(transformRows);
	SlSimdMath::SlMatrix4& transform = transformRows.AsMatrix4();
	WeaponObject::CreateScaleModel(&transform, SlSimdMath::SlSimdFloat(m_pWeapon->m_modelScale), SlSimdMath::SlSimdFloat(m_pWeapon->m_modelScale),
		SlSimdMath::SlSimdFloat(m_pWeapon->m_modelScale));
	transform.row[3] = m_pWeapon->m_position;
	const SePtr<SeInstanceNode> parent(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	if (parent.Get() != 0)
	{
		m_pTrail = static_cast<GameEffectParticleSystem*>(
			RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(static_cast<GenHashTable_GameEffectHashes>(GameEffectHash_SwarmTrail_01)));
		if (m_pTrail != 0 && *m_pTrail->GetSystem() != 0 && (*m_pTrail->GetSystem())->m_pSystem != 0)
		{
			if ((*m_pTrail->GetSystem())->GetParent().Get() != parent.Get())
			{
				m_pTrail->Reparent(parent.Get());
			}
			{
				SeInstanceTransformNode* const target = m_pTrail->GetSystem()->Get();
				target->SignalDirty();
				target->m_bLocalChanged = 1;
				SlSimdMath::CopyMatrix(target->m_local, transform);
			}
			m_pTrail->Restart();
			m_pTrail->Start(0.0f);
			m_pTrail->SetDuration(m_pWeapon->m_age);
			(*m_pTrail->GetSystem())->m_pSystem->Trigger();
		}
		m_pSpawnEffect = static_cast<GameEffectParticleSystem*>(
			RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(static_cast<GenHashTable_GameEffectHashes>(GameEffectHash_SwarmON)));
		if (m_pSpawnEffect != 0 && *m_pSpawnEffect->GetSystem() != 0 && (*m_pSpawnEffect->GetSystem())->m_pSystem != 0)
		{
			if ((*m_pSpawnEffect->GetSystem())->GetParent().Get() != parent.Get())
			{
				m_pSpawnEffect->Reparent(parent.Get());
			}
			{
				SeInstanceTransformNode* const target = m_pSpawnEffect->GetSystem()->Get();
				target->SignalDirty();
				target->m_bLocalChanged = 1;
				SlSimdMath::CopyMatrix(target->m_local, transform);
			}
			m_pSpawnEffect->Restart();
			m_pSpawnEffect->Start(0.0f);
			m_pSpawnEffect->SetSystemActive(m_pSpawnEffect->GetSystem()->Get(), false);
			m_pSpawnEffect->SetDuration(-1.0f);
		}
		m_pBurst = static_cast<GameEffectParticleSystem*>(
			RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(static_cast<GenHashTable_GameEffectHashes>(GameEffectHash_SwarmHIT_01)));
		if (m_pBurst != 0 && *m_pBurst->GetSystem() != 0)
		{
			if ((*m_pBurst->GetSystem())->GetParent().Get() != parent.Get())
			{
				m_pBurst->Reparent(parent.Get());
			}
			{
				SeInstanceTransformNode* const target = m_pBurst->GetSystem()->Get();
				target->SignalDirty();
				target->m_bLocalChanged = 1;
				SlSimdMath::CopyMatrix(target->m_local, transform);
			}
			m_pBurst->Restart();
			m_pBurst->Start(0.0f);
			m_pBurst->SetSystemActive(m_pBurst->GetSystem()->Get(), false);
			m_pBurst->SetDuration(-1.0f);
		}
	}
	m_pWeapon->SetUpAudioInstance(m_pWeapon->m_position);
	m_pWeapon->PlaySound(::kPlay_Appear, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(::kPlay_ActiveLoop, AudioNodesType_Weapon, 0, 1);
}

// InitialiseSwarmHazard: the first time, the bees model is made with its on, idle (looped) and off animations; without
// a model the animation goes again. Otherwise the model hangs from the parent with the matrix scaled by the size, joins
// the effects, starts, plays "on" then the idle loop and ends after its animation (option 2).

void WeaponObject_1stPlaceAttack::InitialiseSwarmHazard(SePtr<SeInstanceNode > parent, const SlSimdMath::SlMatrix4& matrix, float scale)
{
	if (parent.Get() == 0)
	{
		return;
	}
	static const unsigned int ModelUid = SlStringIdHash<78>::Calc("assets/default/weapons/scenes/swarmhazard_entity.mb:se_entity_root_bees.model", kFnvOffsetBasis);
	static const unsigned int AnimOnUid =
		SlStringIdHash<124>::Calc("assets/default/weapons/scenes/swarmhazard_entity.mb:se_entity_root_bees|se_animator_bees|se_anim_stream_bees|weapon_on.anim", kFnvOffsetBasis);
	static const unsigned int AnimLoopUid =
		SlStringIdHash<126>::Calc("assets/default/weapons/scenes/swarmhazard_entity.mb:se_entity_root_bees|se_animator_bees|se_anim_stream_bees|weapon_idle.anim", kFnvOffsetBasis);
	static const unsigned int AnimOffUid =
		SlStringIdHash<125>::Calc("assets/default/weapons/scenes/swarmhazard_entity.mb:se_entity_root_bees|se_animator_bees|se_anim_stream_bees|weapon_off.anim", kFnvOffsetBasis);
	if (m_pAnimation != 0)
	{
		return;
	}
	m_pAnimation = new (0x10) GameEffectAnimation();
	if (m_pAnimation == 0)
	{
		return;
	}
	m_pAnimation->Instance(ModelUid, 0);
	if (m_pAnimation->m_pRoot == 0)
	{
		delete m_pAnimation;
		m_pAnimation = 0;
		return;
	}
	m_pAnimation->AddAnimation(AnimOnUid, 0);
	m_pAnimation->AddAnimation(AnimLoopUid, 1);
	m_pAnimation->AddAnimation(AnimOffUid, 0);
	parent->AddChildTail(SePtr<SeGraphNode >(m_pAnimation->m_pRoot.Get()));
	using namespace SlSimdMath;
	SlVector4 scales;
	SlVec(scale, scale, scale, 1.0f).Store(scales);
	const SlMat scaling(SlVec(scales.X(), 0.0f, 0.0f, 0.0f), SlVec(0.0f, scales.Y(), 0.0f, 0.0f), SlVec(0.0f, 0.0f, scales.Z(), 0.0f),
		SlVec(0.0f, 0.0f, 0.0f, scales.W()));
	const SlMat scaled = Multiply(scaling, SlMat(matrix));
	SeInstanceTransformNode* const node = m_pAnimation->m_pRoot.Get();
	scaled.Store(node->m_local);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		CopyMatrix(node->m_initialMatrix, node->m_local);
	}
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pAnimation);
	m_pAnimation->Start(0.0f);
	m_pAnimation->PlayAnimation(0, false);
	m_pAnimation->PlayAnimation(1, true);
	m_pAnimation->m_options = GameEffectAnimation::kOption_KeepAlive;
}

int WeaponObject_1stPlaceAttack::FindValidCell(unsigned int row, unsigned int& foundRow, unsigned int& foundCell)
{
	if (m_pPatternGrid != 0)
	{
		for (; row < kGridRows; ++row)
		{
			unsigned int cell = 0;
			unsigned int taken = 0;
			if (FindValidCellOnRow(row, cell, taken) != 0)
			{
				const unsigned int cells = m_pPatternGrid->m_invalid[static_cast<int>(row) < 0x1D ? row : 0x1D].m_cells;
				const unsigned int& maxMines = GetSetup()->m_surfaces[m_surfaceType].m_maxMinesPerRow;
				const unsigned int limit = maxMines < cells ? maxMines : cells;
				if (taken < limit)
				{
					foundRow = row;
					foundCell = cell;
					return 1;
				}
			}
		}
	}
	foundRow = 0;
	foundCell = 0;
	return 1;
}

void WeaponObject_1stPlaceAttack::ChangeToSurfaceType(unsigned int type, TriggerPhantomCollisionListener* gate)
{
	InitScales(static_cast<int>(type));
	m_surfaceType = type;
	m_mineModelOffsetY = GetSetup()->m_surfaces[m_surfaceType].m_mineModelOffsetY;
	const SlSimdMath::SlVector4 ahead = SlSimdMath::SlVec::Scalar(5.0f);
	InitLocationInfo(m_startCopy, SlSimdMath::SimdFloatArg(ahead));
	DropPatternGrid* const grid = m_pPatternGrid;
	if (grid != 0)
	{
		const int changed = grid->SetTransformRow(m_mineRow, gate);
		const unsigned int gateRow = m_pPatternGrid->m_transformRow;
		if (changed != 0 && gateRow < kGridRows)
		{
			int step = 0;
			for (unsigned int r = gateRow; r < kGridRows; ++r, ++step)
			{
				SetMaxCellsForRowAtDist(GetTotalDistForRow(static_cast<unsigned int>(step)), r);
			}
		}
		if (static_cast<int>(gateRow) >= 0 && static_cast<int>(gateRow) <= static_cast<int>(m_mineRow))
		{
			m_mineRow = gateRow;
			FindValidCell(gateRow, m_mineRow, m_mineCell);
			DropPatternRow* const second = &m_pPatternGrid->m_transform[static_cast<int>(m_mineRow) < 0x1D ? m_mineRow : 0x1D];
			if (second != 0 && m_mineCell < second->m_cells)
			{
				second->m_bits |= 1u << m_mineCell;
			}
			MarkInvalidCells(m_mineRow, m_mineCell);
			m_minePosition = CalcWorldPosForCell(m_mineRow - gateRow, m_mineCell);
			if (type == static_cast<unsigned int>(kSurface_Air))
			{
				const float height = GetRandomYOffset(kSurface_Air);
				SlSimdMath::SlVector4 across;
				SlSimdMath::SlVec(g_SlVector4_YAxis).Store(across);
				m_location.GetTrackUp(&across);
				(SlSimdMath::SlVec::Splat(height) * SlSimdMath::SlVec(across) + SlSimdMath::SlVec(m_minePosition)).Store(m_minePosition);
			}
		}
	}
	UpdateLandWaterPosition(m_minePosition);
}

// UpdateMoveToTarget: the swarm flies at its speed toward the mine position. Fired backwards, for
// the setup's follow time it starts again from the owner. Within 3 units it arrives: the trail
// fades, the spawn effect bursts there and the swarm hazard is made at the track-oriented pose
// (raised by the hover height); within 100 units it flies straight, further it follows the
// racing line 20 units ahead. The trail and the weapon follow.
void WeaponObject_1stPlaceAttack::UpdateMoveToTarget(float time)
{
	using namespace SlSimdMath;
	if (m_pWeapon == 0)
	{
		return;
	}
	const float step = time * m_startValue;
	if (m_backwards == 1 && m_properties.m_launcher == static_cast<int>(m_rowCount))
	{
		m_flyAwayTime = time + m_flyAwayTime;
		if (m_flyAwayTime <WeaponHelpers::GetWeaponSetupManager()->Get1stPlaceAttackSetup(FirstPlaceAttackVarients_Rear)->m_rearFireFollowOwnerTime)
		{
			m_startCopy = m_pWeapon->m_pOwnerRacer->GetPhysPosition();
		}
	}
	const SlVec toTarget = SlVec(m_minePosition) - SlVec(m_startCopy);
	const float distance = Sqrt(Dot3(toTarget, toTarget)).X();
	const SlVec direction = Normalise3(toTarget);
	if (distance < 3.0f)
	{
		SlMatrix4 pose;
		SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(pose.row[0]);
		SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(pose.row[1]);
		SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(pose.row[2]);
		pose.row[3] = m_minePosition;
		NavRacingLineTracker* const tracker = &m_pWeapon->m_tracker;
		if (tracker != 0)
		{
			tracker->UpdatePosition(m_minePosition, 0);
			GetTrackOrientedPose(m_minePosition, tracker->m_location, pose);
			(SlVec(pose.row[3]) + SlVec(pose.row[1]) * SlVec::Splat(m_mineModelOffsetY)).Store(pose.row[3]);
		}
		if (m_pTrail != 0 && *m_pTrail->GetSystem() != 0 && (*m_pTrail->GetSystem())->m_pSystem != 0)
		{
			m_pTrail->SetDuration(0.016f);
			m_pTrail = 0;
		}
		if (m_pSpawnEffect != 0 && *m_pSpawnEffect->GetSystem() != 0 && (*m_pSpawnEffect->GetSystem())->m_pSystem != 0)
		{
			m_pSpawnEffect->Restart();
			m_pSpawnEffect->Start(0.0f);
			(*m_pSpawnEffect->GetSystem())->m_pSystem->Trigger();
			{
				SeInstanceTransformNode* const target = m_pSpawnEffect->GetSystem()->Get();
				target->SignalDirty();
				target->m_bLocalChanged = 1;
				SlSimdMath::CopyMatrix(target->m_local, pose);
			}
			m_pSpawnEffect->SetDuration(-1.0f);
		}
		InitialiseSwarmHazard(SePtr<SeInstanceNode >(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode), pose, m_scale);
		m_state = FirstPlaceAttackState_Swarming;
	}
	else if (distance < 100.0)
	{
		(SlVec::Splat(step) * direction + SlVec(m_startCopy)).Store(m_startCopy);
	}
	else
	{
		m_pWeapon->m_tracker.UpdatePosition(m_startCopy, 0);
		SlVector4 target;
		if (GetTargetSplinePoint(target) != 0)
		{
			(Normalise3(SlVec(target) - SlVec(m_startCopy)) * SlVec::Splat(step) + SlVec(m_startCopy)).Store(m_startCopy);
			SetW(SlVec(m_startCopy), SlVec::Splat(1.0f)).Store(m_startCopy);
		}
	}
	if (m_pTrail != 0 && *m_pTrail->GetSystem() != 0 && (*m_pTrail->GetSystem())->m_pSystem != 0)
	{
		SlMatrix4 transform;
		SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(transform.row[0]);
		SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(transform.row[1]);
		SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(transform.row[2]);
		transform.row[3] = m_startCopy;
		{
			SeInstanceTransformNode* const target = m_pTrail->GetSystem()->Get();
			target->SignalDirty();
			target->m_bLocalChanged = 1;
			SlSimdMath::CopyMatrix(target->m_local, transform);
		}
	}
	m_pWeapon->m_position = m_startCopy;
}

SlSimdMath::SlVector4 WeaponObject_1stPlaceAttack::PositionMine()
{
	SlSimdMath::SlVector4 result;
	if (m_pPatternGrid != 0)
	{
		unsigned int row = 0;
		unsigned int cell = 0;
		if (FindValidCell(0, row, cell) != 0)
		{
			DropPatternRow* const second = &m_pPatternGrid->m_transform[static_cast<int>(row) < 0x1D ? row : 0x1D];
			if (second != 0 && cell < second->m_cells)
			{
				second->m_bits |= 1u << cell;
			}
			MarkInvalidCells(row, cell);
			const SlSimdMath::SlVector4 position = CalcWorldPosForCell(row, cell);
			m_mineRow = row;
			m_mineCell = cell;
			return position;
		}
	}
	result = g_SlVector4_Zero;
	return result;
}

void WeaponObject_1stPlaceAttack::UpdateSurfaceType(unsigned int type, TriggerPhantomCollisionListener* gate)
{
	if (m_surfaceType == type)
	{
		return;
	}
	if (m_surfaceType != static_cast<unsigned int>(kSurface_Land))
	{
		ChangeToSurfaceType(type, gate);
		return;
	}
	// the change waits until the weapon has moved on (UpdateChangeSurfaceType)
	m_changePending = 1;
	m_changeFrom = m_pWeapon->m_position;
	m_changeTo = type;
	m_pChangeGate = gate;
}

void WeaponObject_1stPlaceAttack::UpdateChangeSurfaceType()
{
	if (m_changePending == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	const float distance = Sqrt(LengthSq3(SlVec(m_changeFrom) - SlVec(m_pWeapon->m_position))).X();
	if (distance > SlVec::Splat(15.0f).X())
	{
		ChangeToSurfaceType(m_changeTo, m_pChangeGate);
		m_changePending = 0;
	}
}

void WeaponObject_1stPlaceAttack::StartAirAttack(WeaponLaunchProperties* props)
{
	if (m_pWeapon == 0 || props == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	SlVec point = SlVec(g_SlVector4_Zero);
	if (m_pOwner != 0)
	{
		SlVector4 position;
		const SlVec placed = SetW(SlVec(PositionMine()), SlVec::Splat(1.0f));
		placed.Store(m_minePosition);
		SlVector4 across;
		placed.Store(position);
		SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(across);
		m_location.GetTrackUp(&across);
		const float height = GetRandomYOffset(kSurface_Air);
		point = SlVec::Splat(height) * SlVec(across) + SlVec(position);
	}
	SetW(point, SlVec::Splat(1.0f)).Store(m_minePosition);
	UpdateLandWaterPosition(m_minePosition);
	WeaponObject* const weapon = m_pWeapon;
	weapon->m_tracker.m_navObjectInfo.Setup(::eNavObjectType_CameoAttacker, weapon->m_hitRadius, 0.0f, 200.0f, 0x141, 50.0f);
}

void WeaponObject_1stPlaceAttack::StartGroundAttack(WeaponLaunchProperties* props, int)
{
	if (m_pWeapon == 0 || props == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 position;
	position = g_SlVector4_Zero;
	if (m_pOwner != 0)
	{
		NavRacingLineLocation unused;
		position = PositionMine();
	}
	SlSimdMath::SetW(SlSimdMath::SlVec(position), SlSimdMath::SlVec::Splat(1.0f)).Store(m_minePosition);
	UpdateLandWaterPosition(m_minePosition);
}

void WeaponObject_1stPlaceAttack::StartWaterAttack(WeaponLaunchProperties* props)
{
	if (m_pWeapon != 0 && props != 0)
	{
		SlSimdMath::SlVector4 position;
		position = g_SlVector4_Zero;
		if (m_pOwner != 0)
		{
			NavRacingLineLocation unused;
			position = PositionMine();
		}
		SlSimdMath::SetW(SlSimdMath::SlVec(position), SlSimdMath::SlVec::Splat(1.0f)).Store(m_minePosition);
		UpdateLandWaterPosition(m_minePosition);
	}
	UpdateLandWaterPosition(m_minePosition);
}

void WeaponObject_1stPlaceAttack::Update(float time)
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	const FirstPlaceAttackState state = m_state;
	switch (state)
	{
	case FirstPlaceAttackState_Moving:
	{
		m_pWeapon->m_age = GetSetup()->m_timer;
		UpdateMoveToTarget(time);
		UpdateChangeSurfaceType();
		SlSimdMath::SlVector4 none;
		SlSimdMath::SlVec(SlSimdMath::cZero).Store(none);
		m_pWeapon->CheckCollision(0, none, 0);
		break;
	}
	case FirstPlaceAttackState_FlyAway:
	{
		UpdateFlyAway(time);
		break;
	}
	case FirstPlaceAttackState_Avoiding:
	{
		UpdateAvoidOwner(time);
		if (m_avoidSpeed == 0.0f)
		{
			m_avoidTime = m_avoidTime - time;
			if (m_avoidTime < 0.0f)
			{
				m_pWeapon->m_age =
					GetSetup()->m_surfaces[m_surfaceType].m_flyAwayBeforeEndTime;
				m_state = FirstPlaceAttackState_FlyAway;
			}
		}
		else
		{
			m_pWeapon->m_age = m_avoidSize;
		}
		UpdateCollision();
		break;
	}
	default:
	{
		if (static_cast<int>(m_surfaceType) == kSurface_Water)
		{
			UpdateLandWaterPosition(m_pWeapon->m_position);
		}
		if (IsOwnerNearby() == 0 && RacingLinesDisabled() == 0)
		{
			if (m_pWeapon->m_age < GetSetup()->m_surfaces[kSurface_Land].m_flyAwayBeforeEndTime)
			{
				m_state = FirstPlaceAttackState_FlyAway;
			}
		}
		else
		{
			m_state = FirstPlaceAttackState_Avoiding;
			m_avoidSize = m_pWeapon->m_age;
			m_avoidTime = GetSetup()->m_surfaces[m_surfaceType].m_avoidPauseDuration;
			m_avoidPoint = m_pWeapon->m_position;
		}
		UpdateCollision();
		break;
	}
	}
	const GameEffect* const animation = m_pAnimation;
	if (animation != 0 && static_cast<const GameEffectAnimation*>(animation)->m_pRoot.Get() != 0)
	{
		SeInstanceTransformNode* const node = static_cast<const GameEffectAnimation*>(animation)->m_pRoot.Get();
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlSimdMath::SlMatrix4* const m = &node->m_local;
		if (m != 0)
		{
			m->row[3] = m_pWeapon->m_position;
			(SlSimdMath::SlVec(m->row[1]) * m_mineModelOffsetY + SlSimdMath::SlVec(m->row[3])).Store(m->row[3]);
			SeInstanceTransformNode* const again = m_pAnimation->m_pRoot.Get();
			again->SignalDirty();
			again->m_bLocalChanged = 1;
			SlSimdMath::CopyMatrix(again->m_local, *m);
		}
	}
	WeaponObject* const moving = m_pWeapon;
	moving->SetUpAudioInstance(moving->m_position);
}

void WeaponObject_1stPlaceAttack::ProcessTransform(TriggerPhantomCollisionListener* gate)
{
	if (gate == 0 || gate->m_pObject == 0)
	{
		return;
	}
	const unsigned int* const hashes = gate->m_pObject->m_messageHashes;
	if (hashes == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < 8; ++i)
	{
		const unsigned int hash = hashes[i];
		switch (hash)
		{
		case HASH_TransformPlane:
		{
			UpdateSurfaceType(kSurface_Air, gate);
			break;
		}
		case HASH_TransformBoat:
		{
			UpdateSurfaceType(kSurface_Water, gate);
			break;
		}
		case HASH_TransformCar:
		{
			UpdateSurfaceType(kSurface_Land, gate);
			break;
		}
		}
	}
}

// Init: the launch properties are kept, the state reset, the variant (the properties' variant) and its row count (5 or 10) set, a pattern grid taken for the
// owner's launch (the four 500-byte pattern grids keyed by racer and launch id, with a used count),
// the weapon sized from the setup (scales 1) at the owner's position (variant 1) or the launch position,
// the target followed along its racing line, the surface type (the launch surface 1 is water type 2, 2 is type 1), the location and grid
// set from the forward distance, the scales set and the attack for the type started; the start
// position is kept with the setup's values.
void WeaponObject_1stPlaceAttack::Init(WeaponLaunchProperties* props)
{
	if (props == 0)
	{
		return;
	}
	m_properties = *props;
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0 || weapon->m_pOwnerRacer == 0)
	{
		return;
	}
	Reset();
	m_backwards = props->m_alternate != 0;
	m_rowCount = props->m_alternate != 0 ? 5 : 10;
	g_WeaponObject_1stPlaceAttack_DropPatterns.GetPatternGrid(m_pWeapon->m_pOwnerRacer,
		static_cast<unsigned int>(m_pWeapon->m_launchGroup), &m_pPatternGrid);
	m_location.Clear();
	m_flyAwaySounds = 0;
	m_pWeapon->m_age = GetSetup()->m_timer;
	m_pWeapon->m_lifetime = GetSetup()->m_timer;
	m_pWeapon->m_hitRadius = 1.0f;
	m_pWeapon->m_modelScale = 1.0f;
	if (m_backwards == 1)
	{
		m_start = props->m_pRacer->GetPhysPosition();
	}
	else
	{
		m_start = props->m_position;
	}
	m_pWeapon->m_collision.m_collides = 1;
	if (props->m_targetIndex >= 0)
	{
		m_pOwner = RaceHandler::GetCar(props->m_targetIndex);
	}
	const Racer* const target = m_pOwner;
	if (target != 0)
	{
		m_pWeapon->m_tracker
			.SetFixedRacingLine(target->m_lineTracker.m_location.m_pLine, static_cast<unsigned int>(target->m_lineTracker.m_location.m_segment), 0);
	}
	m_surfaceType = kSurface_Land;
	if (props->m_surface == WeaponSurfaceTypes_Air)
	{
		m_surfaceType = kSurface_Air;
	}
	else if (props->m_surface == WeaponSurfaceTypes_Water)
	{
		m_surfaceType = kSurface_Water;
	}
	m_changeTo = m_surfaceType;
	const SlSimdMath::SlVector4 distance =
		GetDistanceForwardBasedOnVelocity(&m_properties, static_cast<int>(m_surfaceType), m_rowCount);
	InitLocationInfo(m_properties.m_targetPosition, SlSimdMath::SimdFloatArg(distance));
	InitGridPattern();
	InitScales(static_cast<int>(m_surfaceType));
	if (static_cast<int>(m_surfaceType) == kSurface_Water)
	{
		StartWaterAttack(props);
	}
	else if (static_cast<int>(m_surfaceType) == kSurface_Air)
	{
		StartAirAttack(props);
	}
	else
	{
		StartGroundAttack(props, 0);
	}
	m_mineModelOffsetY = GetSetup()->m_surfaces[m_surfaceType].m_mineModelOffsetY;
	const float value = GetSetup()->m_surfaces[m_surfaceType].m_travelToMineSpeed;
	m_startCopy = m_start;
	m_startValue = value;
}

void WeaponObject_1stPlaceAttack::HitTriggerPhantom(TriggerPhantomCollisionListener* gate)
{
	if (gate == 0 || gate->m_pObject == 0 || m_pWeapon == 0)
	{
		return;
	}
	const Racer* const owner = m_pWeapon->m_pOwnerRacer;
	if (owner == 0 || owner->m_pRacerStats == 0)
	{
		return;
	}
	const int lap = owner->m_pRacerStats->m_currentLap;
	if (lap >= 0 && gate->m_pObject->m_lapEnabled[lap] != 0)
	{
		ProcessTransform(gate);
	}
}
