#pragma once
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
// Hand-written: the render-side data of a particle system node (SeInstanceParticleSystemNode), from its
// code and the original's names (SeParticleSystemDrawInfo is the original's type of the draw functions' last
// argument).
// Known:
// - SeParticleSystemDrawInfo, 0x58 bytes, one per particle container: the vertex and index ranges written by
// SetRenderVertexData (the vertex count is -1 until written), the render state SetupParticleDrawInfo
// builds, the two textures (counted resources) and the material technique; SubmitDraw prints them as
// "BV VS BI IC T". A new one clears its render state masks, then is cleared, and its last three words are
// 0xADADADAD;
// - SeParticleDrawInfoArray, the node's array of them: items, a word nothing reads, count, capacity, growth
// (16); Reserve drops the old items (no copy) before allocating, Resize constructs or destroys the items
// between the counts. The memory comes from the particle library's allocation hooks;
// - SeParticleSystemSceneUpdate, the 0x70-byte payload of the render command the node queues when its world
// matrix changes: the world matrix, the system's bounds, whether the bounds and matrix are valid, and the
// definition's force-opaque flag (bit 6);
// - SeQueueMemberRenderCommand, the render command block (for this payload): {the call, the dispatcher, the
// payload, the block size}, the payload, then the object and the member to call, allocated from the render
// command ring under the command lock, which stays held until RenderCommand_Submit.
// Guessed: the names of the array, payload and command types and of their fields; not verified against the
// running game.
#include <new>
#include "SlRender/Common/SlTexture.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABB_MinMax.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlRender/Common/SlRenderState.h"

class SlTexture;
class SlRenderContext;

#include "SlParticle/Common/SlParticleAllocator.h"

struct SeParticleSystemDrawInfo
{
	SeParticleSystemDrawInfo()
	{
		Clear();
		m_unknown4C = 0xADADADAD;
		m_unknown50 = 0xADADADAD;
		m_unknown54 = 0xADADADAD;
	}
	~SeParticleSystemDrawInfo();                    // 0x00527080

	void Clear();                                   // 0x00527190

	unsigned int m_baseVertex;                      // +0x00 "BV"
	unsigned int m_baseIndex;                       // +0x04 "BI"
	int m_vertexCount;                              // +0x08 "VS" (-1: not written yet)
	unsigned int m_indexCount;                      // +0x0C "IC"
	SlRenderState m_renderState;                  // +0x10
	SlResPtr<SlTexture> m_texture;             // +0x40
	SlResPtr<SlTexture> m_texture2;            // +0x44
	unsigned int m_technique;                       // +0x48 "T"
	unsigned int m_unknown4C;                      // +0x4C
	unsigned int m_unknown50;                      // +0x50
	unsigned int m_unknown54;                      // +0x54
};

class SeParticleDrawInfoArray
{
public:
	SeParticleDrawInfoArray() : m_count(0), m_capacity(0), m_growBy(16) {}
	~SeParticleDrawInfoArray() { Free(); }

	// the items' memory freed (the items are not destroyed)
	void Free()
	{
		if (m_pItems != 0)
		{
			g_SlParticleAllocator.m_pFree(m_pItems);
			m_pItems = 0;
		}
		m_count = 0;
		m_capacity = 0;
	}

	void Reserve(unsigned int capacity);            // 0x005251C0
	void Resize(unsigned int count);                // 0x005283F0

	SeWeakPtr<SeParticleSystemDrawInfo> m_pItems; // +0x00 (8 bytes)
	unsigned int m_count;                           // +0x08
	unsigned int m_capacity;                        // +0x0C
	unsigned int m_growBy;                          // +0x10
};

__declspec(align(16)) struct SeParticleSystemSceneUpdate
{
	SeParticleSystemSceneUpdate() : m_hasBounds(1), m_hasMatrix(1) {}

	SlSimdMath::SlMatrix4 m_world;                // +0x00
	SlAABB_MinMax m_bounds;                       // +0x40
	unsigned int m_hasBounds;                       // +0x60
	unsigned int m_hasMatrix;                       // +0x64
	unsigned int m_forceOpaquePass;                 // +0x68
};

#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRenderCommand.h"
