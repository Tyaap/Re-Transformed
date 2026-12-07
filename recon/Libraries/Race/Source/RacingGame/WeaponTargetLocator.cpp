#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "WeaponHelpers.h"
#include "WeaponTargetLocator.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include <emmintrin.h>
#include "Libraries/Race/Source/GameDatabase.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The defaults of an auto aim setup; the XML overrides them.
WeaponAutoAimSetup::WeaponAutoAimSetup()
{
	m_fov = kQuarterPi;
	m_fovTop = kQuarterPi;
	m_fovBottom = kQuarterPi;
	m_systemDebugRender = 0;
	m_enabled = 0;
	m_maxDistance = 150.0f;
	m_minDistance = 2.0f;
	m_fovStartOffsetY = 0.0f;
	m_maxNumTargets = 1;
	m_fovStartOffsetX = 0.0f;
	m_targetMoveRate = 0.5f;
	m_minTimeOnTarget = 0.58f;
	float selectionDistance[6];
	selectionDistance[0] = 0.05f;
	selectionDistance[1] = 0.175f;
	selectionDistance[2] = 0.875f;
	selectionDistance[3] = 1.0f;
	selectionDistance[4] = 1.0f;
	selectionDistance[5] = 1.0f;
	m_worldDistToSelectionDist.Initialise(6, selectionDistance);
}

bool WeaponTargetLocator::IsPointInFOV(const SlSimdMath::SlVector4& point)
{
	using namespace SlSimdMath;
	const WeaponAutoAimSetup* const setup = m_pSetup;
	const SlVec p(point);
	if (AllLess(SlVec::Zero(), Dot3Splat(Normalise3(SlVec(-setup->m_fovStartOffsetX, 0.0f, 0.0f, 0.0f) + p), SlVec(&m_planes[0].X()))))
	{
		return false;
	}
	if (AllLess(SlVec::Zero(), Dot3Splat(Normalise3(SlVec(setup->m_fovStartOffsetX, 0.0f, 0.0f, 0.0f) + p), SlVec(&m_planes[1].X()))))
	{
		return false;
	}
	if (AllLess(SlVec::Zero(), Dot3Splat(Normalise3(SlVec(0.0f, -setup->m_fovStartOffsetY, 0.0f, 0.0f) + p), SlVec(&m_planes[2].X()))))
	{
		return false;
	}
	return !AllLess(SlVec::Zero(), Dot3Splat(Normalise3(SlVec(0.0f, setup->m_fovStartOffsetY, 0.0f, 0.0f) + p), SlVec(&m_planes[3].X())));
}

void WeaponTargetLocator::Reset()
{
	m_rangeScale = 1.0f;
	m_range = 0.0f;
	m_locking = 1;
	m_targetsStale = 1;
	m_fireHeld = 0;
	m_unknown2B8 = 0;
	m_numCandidates = 0;

	for (unsigned int i = 0; i < 10; ++i)
	{
		WeaponTarget& target = m_targets[i];
		target.m_pName = "";
		target.m_pRacer = 0;
		target.m_unknown8 = 0;
		// "very far away"
		SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_set_ss(3.4028235e37f))).Store(target.m_score);
		target.m_inView = 0;
		m_pTargetSlots[i] = 0;
	}

	m_pBestTarget = 0;
	m_unknown29C = 0.0f;
	m_unknown2A0 = 0;
	m_unknown2A4 = 0.0f;
	m_unknown2A8 = 0;
	m_unknown2AC = 0.0f;
	m_unknown2B0 = 0;
	m_unknown2B4 = 0.0f;
}

bool WeaponTargetLocator::IsCarInFront(Racer* racer)
{
	using namespace SlSimdMath;
	if (m_pRacer != 0 && racer != 0)
	{
		const SlVector4& from = m_pRacer->GetPhysPosition();
		const SlVec toward = SlVec(racer->GetPhysPosition()) - from;
		if (AllLess(SlVec::Splat(0.0f), Dot3Splat(SlVec(&m_pRacer->GetPhysicsBody()->m_shapeTransform.row[2].X()), toward)))
		{
			return true;
		}
	}
	return false;
}

void WeaponTargetLocator::CalculateFOVPlanes()
{
	using namespace SlSimdMath;
	if (m_pSetup == 0)
	{
		return;
	}
	SlVec(g_SlVector4_XAxis).Store(&m_planes[0].X());
	SlVec(g_SlVector4_XAxis).Store(&m_planes[1].X());
	SlVec(g_SlVector4_YAxis).Store(&m_planes[2].X());
	SlVec(g_SlVector4_YAxis).Store(&m_planes[3].X());
	SlMatrix4A identity;
	SlMatrix4A rotation;
	SetIdentityRows(identity, rotation);
	SlMatrix_RotateLocalY(m_pSetup->m_fov, rotation.AsMatrix4());
	TransformNormal(SlVec(m_planes[0]), rotation).Store(&m_planes[0].X());
	SlVec(m_planes[0]).Store(&m_planes[1].X());
	const SlVec mirror = (Xor(SignMask(), SlVec(g_SlVector4_XAxis)) + SlVec(g_SlVector4_YAxis)) + SlVec(g_SlVector4_ZAxis);
	(mirror * SlVec(m_planes[1])).Store(&m_planes[1].X());
	CopyMatrix(rotation, identity);
	SlMatrix_RotateLocalX(-m_pSetup->m_fovTop, rotation.AsMatrix4());
	TransformNormal(SlVec(m_planes[2]), rotation).Store(&m_planes[2].X());
	CopyMatrix(rotation, identity);
	SlMatrix_RotateLocalX(m_pSetup->m_fovBottom, rotation.AsMatrix4());
	Xor(SlVec(m_planes[3]), SignMask()).Store(&m_planes[3].X());
	TransformNormal(SlVec(m_planes[3]), rotation).Store(&m_planes[3].X());
}

void WeaponTargetLocator::GetWeaponTransform(SlSimdMath::SlMatrix4& transform)
{
	using namespace SlSimdMath;
	if (m_pRacer == 0)
	{
		SlMat(SlVec(cXAxis), SlVec(cYAxis), SlVec(cZAxis), SlVec(cWAxis)).Store(transform);
	}

	// the vehicle body's transform, moved by the muzzle offset
	const SlBody* const body = m_pRacer->GetPhysicsBody();
	CopyMatrix(transform, body->m_shapeTransform);
	(SlVec(m_muzzleOffset) + SlVec(transform.row[3])).Store(transform.row[3]);
}
WeaponTargetLocator::~WeaponTargetLocator()
{
}

WeaponTargetLocator::WeaponTargetLocator()
{
	WeaponTarget* target = m_targets;
	int count = 9;
	do
	{
		target->m_pName = "";
		target->m_pRacer = 0;
		target->m_unknown8 = 0;
		SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_set_ss(3.4028235e37f))).Store(target->m_score);
		target->m_inView = 0;
		++target;
	} while (--count >= 0);
	m_pBestTarget = 0;
	m_unknown29C = 0.0f;
	m_unknown2A0 = 0;
	m_unknown2A4 = 0.0f;
	m_unknown2A8 = 0;
	m_unknown2AC = 0.0f;
	m_unknown2B0 = 0;
	m_unknown2B4 = 0.0f;
	m_pRacer = 0;
	m_pSetup = 0;
	m_planesBuilt = 0;
	m_unknown64 = 3.0f;
	m_fireHeld = 0;
	m_muzzleOffset = g_SlVector4_Zero;
	CalculateFOVPlanes();
	Reset();
}

// UpdatePotentialTargets: every active racer (but the owner, those flagged out of lock-on 0x6000000 or 0x40, and those behind) is
// taken into the weapon's space; one between the setup's minimum and the locator's maximum distance ahead, in the cone and in sight
// (from the muzzle height) becomes a candidate: its entry (0x30 bytes: the racer, the score, flagged) gets the absolute offset scaled
// by the setup's distance curve and the count goes up. The entry with the smallest scored x is returned.
WeaponTarget* WeaponTargetLocator::UpdatePotentialTargets()
{
	using namespace SlSimdMath;
	m_numCandidates = 0;
	SlMatrix4A weapon;
	GetWeaponTransform(weapon.AsMatrix4());
	SlVector4 best = SlVec::Splat(3.4028235e+37f);
	WeaponTarget* bestEntry = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		WeaponTarget* const entry = &m_targets[i];
		entry->m_inView = 0;
		SlVec::Splat(3.4028235e+37f).Store(&entry->m_score.X());
		Racer* const racer = entry->m_pRacer;
		if (racer == 0 || racer == m_pRacer || (racer->m_statusController.m_activeStatusMask & 0x6000000) != 0 ||
			(racer->m_statusController.m_activeStatusMask & 0x40) != 0 || !IsCarInFront(racer))
		{
			continue;
		}
		const SlVector4& position = racer->GetPhysPosition();
		const SlMat axes = Transpose(SlMat(weapon.AsMatrix4()));
		SlVector4 local = SetW(TransformNormal(SlVec(position) - SlVec(weapon.r3), axes), position);
		if ((MoveMask(CmpLt(SlVec(local), SlVec::Splat(m_range))) & 4) == 0)
		{
			continue;
		}
		if ((MoveMask(CmpLt(SlVec::Splat(m_pSetup->m_minDistance), SlVec(local))) & 4) == 0)
		{
			continue;
		}
		if (!IsPointInFOV(local))
		{
			continue;
		}
		SlSimdMath::SlSimdFloat height;
		height.m_value = _mm_load_ss(&m_muzzleOffset.Y());
		if (WeaponHelpers::HasLineOfSight(m_pRacer, racer, height) == 0)
		{
			continue;
		}
		local = AndNot(SignMask(), SlSimdMath::SlVec(local));
		const float t = (local.Z() - m_pSetup->m_minDistance) / (m_range - m_pSetup->m_minDistance);
		const SlVec score = SlVec::Splat(m_pSetup->m_worldDistToSelectionDist.GetValue(t)) * SlVec(local);
		if ((MoveMask(CmpLe(score, SlSimdMath::SlVec(best))) & 1) != 0)
		{
			bestEntry = entry;
			best = score;
		}
		score.Store(&entry->m_score.X());
		entry->m_inView = 1;
		m_numCandidates += 1;
	}
	return bestEntry;
}

void WeaponTargetLocator::UpdateTargetLocator(float)
{
	const WeaponAutoAimSetup* const setup = m_pSetup;
	if (m_pRacer == 0 || setup == 0)
	{
		return;
	}
	m_range = setup->m_maxDistance * m_rangeScale;
	if (m_targetsStale != 0)
	{
		for (int i = 0; i < 10; ++i)
		{
			Racer* const car = (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[i];
			WeaponTarget* const target = &m_targets[i];
			target->m_pName = "";
			target->m_pRacer = 0;
			target->m_unknown8 = 0;
			SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_set_ss(3.4028235e37f))).Store(target->m_score);
			target->m_inView = 0;
			target->m_pRacer = car;
			target->m_pName = car == 0 ? 0 : car->m_pRacerInfo->m_pDisplayName;
			m_pTargetSlots[i] = car != 0 ? target : 0;
		}
		m_targetsStale = 0;
	}
	if (m_planesBuilt == 0)
	{
		CalculateFOVPlanes();
		m_planesBuilt = 1;
	}
	const int locking = m_pSetup->m_maxNumTargets;
	m_locking = locking;
	if (locking != 0)
	{
		m_pBestTarget = UpdatePotentialTargets();
	}
}
