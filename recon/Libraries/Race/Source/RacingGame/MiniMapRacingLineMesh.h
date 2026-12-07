#pragma once
// A racing line's minimap mesh (0x60 bytes), as MiniMap::MiniMapTrackGen_Full holds them (an array made by
// new (0x10) RacingLineMesh[n]: 16-aligned, so new[] keeps the count in a 16-byte cookie).
// Assumed: every name here (from what MiniMapTrackGen_Full does with the fields).
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include <float.h>

namespace MiniMap { struct RacingLineMesh; }
namespace SlSimdMath { class SlVector4; }

namespace MiniMap
{
	struct __declspec(align(16)) RacingLineMesh
	{
		// an empty bounding box, no geometry, the default colour, hidden and black
		RacingLineMesh()
		{
			const __m128 largest = _mm_set_ss(FLT_MAX);
			SlSimdMath::SlVec(_mm_shuffle_ps(largest, largest, 0)).Store(m_boundsMin);
			const __m128 smallest = _mm_set_ss(-FLT_MAX);
			SlSimdMath::SlVec(_mm_shuffle_ps(smallest, smallest, 0)).Store(m_boundsMax);
			m_pVertices = 0;
			m_pIndices = 0;
			m_vertexCount = 0;
			m_indexCount = 0;
			m_colour = SlColourStatic<SlColourRGBA>::BLACK.m_packed;
			m_fadeFlags = 0;
			SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(m_current);
			SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(m_target);
		}
		~RacingLineMesh();   // 0x0075B850 (folded empty body; the delete[] element destructor in ~MiniMapTrackGen_Full)

		enum
		{
			kFade_Shown = 1,     // bit 0: the line is drawn
			kFade_In = 2,        // bit 1: fading in
			kFade_Out = 4        // bit 2: fading out
		};

		SlSimdMath::SlVector4 m_boundsMin;     // +0x00
		SlSimdMath::SlVector4 m_boundsMax;     // +0x10
		SlSimdMath::SlVector4* m_pVertices;    // +0x20 the track's shared vertex pairs
		short* m_pIndices;                       // +0x24 two triangles per drawn segment
		char m_unknown28[0x8];                    // +0x28
		unsigned int m_vertexCount;              // +0x30
		unsigned int m_indexCount;               // +0x34
		union                                    // +0x38 red, green, blue, alpha
		{
			unsigned int m_colour;
			unsigned char m_colourBytes[4];
		};
		unsigned int m_fadeFlags;                // +0x3C kFade_*
		SlSimdMath::SlVector4 m_current;       // +0x40 the colour multiplier now
		SlSimdMath::SlVector4 m_target;        // +0x50 the colour multiplier it moves towards
	};
}
