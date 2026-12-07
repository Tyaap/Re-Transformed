#pragma once
// Hand-written. A CarSkidMarks surface material slot (five, 0x14 bytes each; laid out
// from the constructor, SetupMaterial and OnSceneManager_Task in Libraries/Race/Source/RacingGame/CarSkidMarks.cpp).
// Not verified against the running game. The names are assumed.
#include "SkidSegmentState.h"
#include "SlSceneManager/Common/SlResPtr.h"

class SlMaterial2;

// What the main thread changed in one frame, sealed and handed to the render thread: four of them,
// 0x34 bytes each, held by CarSkidMarks. One bit a segment.
// a skid mark vertex: the inner and outer points, the packed normal and direction across (four
// halves each), the texture u (a half), the alpha and the surface (4: none)
struct SkidMarkVertex
{
	float m_inner[3];
	float m_outer[3];
	unsigned short m_normal[4];
	unsigned short m_across[4];
	unsigned short m_u;
	unsigned char m_alpha;
	unsigned char m_surface;
};

struct CarSkidMarkDelta
{
	unsigned int m_slot;                    // +0x00 its bit in the pool
	unsigned int m_reset[5];                // +0x04 the segments emptied
	unsigned int m_changed[5];              // +0x18 the segments written
	SkidSegmentState* m_pStates;          // +0x2C one a segment
	SkidMarkVertex* m_pVertices;          // +0x30 two a segment

	// the marks allocate the deltas with new[].
	CarSkidMarkDelta() {}
	~CarSkidMarkDelta() {}
};

struct SkidMaterialSlot
{
	SlResPtr<SlMaterial2> m_material;  // +0x00
	unsigned int m_decay;                   // +0x04 the fade last set (-1: none)
	int m_colourBuffer;                     // +0x08 gColourMul's constant buffer (-1: none)
	int m_colourOffset;                     // +0x0C its element in the buffer
	unsigned char m_colourIsFloat;          // +0x10 a float4 (else a half4)
	unsigned char m_pad11[3];               // +0x11
};
