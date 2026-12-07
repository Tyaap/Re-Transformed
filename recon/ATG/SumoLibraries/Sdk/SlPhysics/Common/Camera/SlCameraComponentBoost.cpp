// The boost camera widens the field of view: each boost (a level above 0 with more than half the
// boost amount) restarts the oldest of ten kicks with the magnitude the level gives. A kick follows
// the field of view curve over its length, then springs back; kicks other than the newest fade over
// the weight decrease time. The largest weighted offset widens the view, and with a preserve
// distance the eye moves along z to keep what is at that distance the same size. A camera reset
// (the subject changed) ends every kick.
//
// Differs by design: the second running maximum of the original's offsets is never read.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlCameraComponentBoostInstance.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCommonClass.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	const unsigned int kNumBoosts = 10;
}

void SlCameraComponentBoostInstance::UpdateBoost(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& position,
	const SlSimdMath::SlVector4&, float& fov, const SlCameraComponentBoostDef& def)
{
	if (common.m_dt == 0.0f)
	{
		return;
	}
	float length = def.m_fovCurve.m_fXMax;
	if (common.m_subjectChanged != 0)
	{
		length = static_cast<float>(length + 1.0);
		for (unsigned int i = 0; i < kNumBoosts; ++i)
		{
			m_boosts[i].m_offset = 0.0f;
			m_boosts[i].m_speed = 0.0f;
			m_boosts[i].m_time = length;
			m_boosts[i].m_weight = 1.0f;
			m_boosts[i].m_magnitude = 1.0f;
		}
		m_newest = 0;
		return;
	}
	if (def.m_bEnabled == 0)
	{
		return;
	}

	// a boost restarts the oldest kick
	const SlCameraSubject* const subject = common.m_pSubject;
	if (subject->m_boostLevel > 0 && subject->m_boostAmount > 0.5f)
	{
		float oldest = 0.0f;
		m_newest = 0;
		for (unsigned int i = 0; i < kNumBoosts; ++i)
		{
			if (oldest < m_boosts[i].m_time)
			{
				m_newest = i;
				oldest = m_boosts[i].m_time;
			}
		}
		SlCameraBoost& boost = m_boosts[m_newest];
		const float magnitude = def.m_boostLevelMulCurve.GetValue(static_cast<float>(common.m_pSubject->m_boostLevel));
		boost.m_offset = 0.0f;
		boost.m_speed = 0.0f;
		boost.m_time = 0.0f;
		boost.m_weight = 1.0f;
		boost.m_magnitude = magnitude;
	}

	for (unsigned int i = 0; i < kNumBoosts; ++i)
	{
		SlCameraBoost& boost = m_boosts[i];
		if (length > boost.m_time)
		{
			boost.m_offset = def.m_fovCurve.GetSplineValue(boost.m_time) * boost.m_magnitude;
		}
		else
		{
			const float speed = (-boost.m_offset * def.m_fSpringStrRestore - def.m_fSpringDampRestore * boost.m_speed) * common.m_dt + boost.m_speed;
			boost.m_speed = speed;
			boost.m_offset = speed * common.m_dt + boost.m_offset;
		}
		boost.m_time = common.m_dt + boost.m_time;
		if (i != m_newest && def.m_fWeightDecreaseTime > 0.0f)
		{
			const float weight = boost.m_weight - common.m_dt / def.m_fWeightDecreaseTime;
			boost.m_weight = weight;
			if (weight < 0.0f)
			{
				boost.m_weight = 0.0f;
			}
		}
	}

	// the largest weighted offset
	float widest = 0.0f;
	float widestAgain = 0.0f;
	for (unsigned int i = 0; i < kNumBoosts; ++i)
	{
		const float offset = m_boosts[i].m_weight * m_boosts[i].m_offset;
		if (i == 0)
		{
			widest = offset;
			widestAgain = offset;
		}
		else
		{
			if (widest < offset)
			{
				widest = offset;
			}
			if (widestAgain < offset)
			{
				widestAgain = offset;
			}
		}
	}
	const float preserve = def.m_fPreserveFOVDistance;
	if (preserve != 0.0f)
	{
		const double z = position.Z();
		const float before = tanf(static_cast<float>(fov * static_cast<double>(kDegreesToRadians) * 0.5));
		const float after = tanf(static_cast<float>((fov + widest) * static_cast<double>(kDegreesToRadians) * 0.5));
		const float pull = (1.0f - before / after) * preserve;
		position.Z() = static_cast<float>(z - pull * z);
	}
	fov = fov + widest;
}
