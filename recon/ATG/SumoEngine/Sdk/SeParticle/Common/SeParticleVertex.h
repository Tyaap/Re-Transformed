#pragma once
// Hand-written: one corner of a particle billboard in the particle manager's vertex stream, 0x20
// bytes, as SeParticleVertex::Set writes it for
// SeInstanceParticleSystemNode::SetRenderVertexData: the particle's position, its
// colour (four bytes), the texture coordinate (u and v as halves), the corner's offset from the
// position (x and y as halves), the particle's velocity (three halves) and which corner it is
// (0..3, the shader's corner index).
//
// Guessed: the names (the velocity is the particle container's stream 2). Not verified against
// the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

struct SeParticleVertex
{
	void Set(float x, float y, float z, const unsigned int& colour, unsigned short u, unsigned short v,
		const SlSimdMath::SlVector4& corner, unsigned short velocityX, unsigned short velocityY,
		unsigned short velocityZ, unsigned short cornerIndex);         // 0x00525230

	float m_position[3];                // +0x00
	unsigned int m_colour;              // +0x0C
	unsigned short m_uv[2];             // +0x10 halves
	unsigned short m_corner[2];         // +0x14 halves
	unsigned short m_velocity[3];       // +0x18 halves
	unsigned short m_cornerIndex;       // +0x1E
};
