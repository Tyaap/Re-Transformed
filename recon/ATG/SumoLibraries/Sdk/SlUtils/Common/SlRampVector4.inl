#pragma once
// The vector ramp's lookup. The key times are SlSimdFloats (lane 0 used), the values vectors.
// Each lane of the position is placed between the two keys around its x; outside the keys, the first or last value.
#include "SlMaths/Common/SlSimd.h"
#include "SlCore/Common/SlDebug.h"

class SlRampVector4;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

inline void SlRampVector4::GetValue(const SlSimdMath::SlVector4& position, SlSimdMath::SlVector4* value) const
{
	const SlSimdMath::SlSimdFloat* const times = m_positions.m_pData;
	const SlSimdMath::SlVector4* const values = m_values.m_pData;
	const unsigned char* const lookup = m_pLookup;
	const unsigned int count = m_count;
	if (lookup != 0)
	{
		if (m_lookupDirty != 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlUtils/Common/SlRamp.h", 450);
			SlDebugPrintf(2, "SlRamp::GetValue(). Ramp Lookup Table needs Rebuilding! Rebuild Table after setting ElementPositions.");
			return;
		}
		const unsigned int key = lookup[static_cast<unsigned char>(
			0.0 > position.X() * 255.0 ? 0.0 : (position.X() * 255.0 > 255.0 ? 255.0 : position.X() * 255.0))];
		using SlSimdMath::SlVec;
		const SlVec start = SlSimdMath::SplatX(SlVec(times[key]));
		const SlVec span = SlSimdMath::SplatX(SlVec(times[key + 1])) - start;
		const SlVec range = SlVec(values[key + 1]) - SlVec(values[key]);
		// a NaN fraction becomes 0
		const SlVec t = SlSimdMath::Min(SlSimdMath::Max((SlVec(position) - start) / span, SlSimdMath::SlVec(SlSimdMath::cZero)),
			SlSimdMath::SlVec(SlSimdMath::cOne));
		(range * t + SlVec(values[key])).Store(*value);
		return;
	}
	// the search works on whole vectors too: the times' x, and the fraction splatted (no clamp)
	using SlSimdMath::SlVec;
	if (count != 1)
	{
		for (unsigned int key = 0; key < count - 1; ++key)
		{
			if (SlVec(times[key]).X() <= SlVec(position).X() && SlVec(position).X() < SlVec(times[key + 1]).X())
			{
				const SlVec start = SlSimdMath::SplatX(SlVec(times[key]));
				const SlVec span = SlSimdMath::SplatX(SlVec(times[key + 1])) - start;
				const SlVec range = SlVec(values[key + 1]) - SlVec(values[key]);
				const SlVec t = (SlSimdMath::SplatX(SlVec(position)) - start) / span;
				(range * t + SlVec(values[key])).Store(*value);
				return;
			}
		}
	}
	if (SlVec(times[0]).X() <= SlVec(position).X())
	{
		if (SlVec(times[count - 1]).X() <= SlVec(position).X())
		{
			*value = values[count - 1];
		}
		return;
	}
	*value = values[0];
}
