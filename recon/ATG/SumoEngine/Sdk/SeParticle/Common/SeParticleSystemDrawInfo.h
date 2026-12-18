#pragma once
// The render-side data of a particle system node (SeInstanceParticleSystemNode):
// - SeParticleSystemDrawInfo, one per particle container: the vertex and index ranges written by SetRenderVertexData (the
// vertex count is -1 until written), the render state SetupParticleDrawInfo builds, the two textures and the material
// technique; SubmitDraw prints them as "BV VS BI IC T";
// - SeParticleDrawInfoArray, the node's array of them, from the particle library's allocation hooks; Reserve drops the
// old items, Resize constructs or destroys the items between the counts;
// - SeParticleSystemSceneUpdate, the payload of the render command queued when the node's world matrix changes;
// - SeQueueMemberRenderCommand, that command's block, allocated from the render command ring under the command lock,
// which stays held until RenderCommand_Submit.
// Guessed: the names of the array, payload and command types and of their fields.
#include "SlCore/Common/SeWeakPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlMaths/Common/SlAABB_MinMax.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlParticle/Common/SlParticleAllocator.h"
#include <new>

class SlTexture;

// Not in the original: the frames the render thread has finished drawing (SeParticleManager::OnRenderingComplete)
extern unsigned int g_SeParticle_RenderFrame;

struct SeParticleSystemDrawInfo
{
	SeParticleSystemDrawInfo()
	{
		Clear();
		m_frame = g_SeParticle_RenderFrame;
		m_pad50 = 0xADADADAD;
		m_pad54 = 0xADADADAD;
	}
	~SeParticleSystemDrawInfo();  // 0x00527080

	void Clear();  // 0x00527190

	unsigned int m_baseVertex; // +0x00 "BV"
	unsigned int m_baseIndex; // +0x04 "BI"
	int m_vertexCount; // +0x08 "VS" (-1: not written yet)
	unsigned int m_indexCount; // +0x0C "IC"
	SlRenderState m_renderState; // +0x10
	SlResPtr<SlTexture> m_texture; // +0x40
	SlResPtr<SlTexture> m_texture2; // +0x44
	unsigned int m_technique; // +0x48 "T"
	unsigned int m_frame; // +0x4C not in the original (padding): the frame it was last cleared in or for
	unsigned int m_pad50; // +0x50
	unsigned int m_pad54; // +0x54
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

	void Reserve(unsigned int capacity);  // 0x005251C0
	void Resize(unsigned int count);  // 0x005283F0

	SeWeakPtr<SeParticleSystemDrawInfo> m_pItems; // +0x00 (8 bytes)
	unsigned int m_count; // +0x08
	unsigned int m_capacity; // +0x0C
	unsigned int m_growBy; // +0x10
};

__declspec(align(16)) struct SeParticleSystemSceneUpdate
{
	SeParticleSystemSceneUpdate() : m_hasBounds(1), m_hasMatrix(1), m_forceOpaquePass(0) {}

	SlSimdMath::SlMatrix4 m_world; // +0x00
	SlAABB_MinMax m_bounds; // +0x40
	unsigned int m_hasBounds; // +0x60
	unsigned int m_hasMatrix; // +0x64
	unsigned int m_forceOpaquePass; // +0x68
};

#include "SlRender/Common/SlRenderCommand.h"
