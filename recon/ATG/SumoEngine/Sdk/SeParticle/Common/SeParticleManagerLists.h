#pragma once
// The lists of the particle manager (and the same node list on the window manager).
//
// Guessed: the class names.
#include "SlCore/Common/SeWeakPtr.h"
#include "SeCore/Common/SeNodeRefArray.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticle/Common/SlParticleAllocator.h"
#include <string.h>

class SeDefinitionParticleEmitterNode;
class SeGraphNode;

class SlParticleStyle;

// A style changed on an emitter: applied at the frame's end.
struct SeParticleStyleChange
{
	SeGraphNode* m_pSystemNode; // +0x00
	SeDefinitionParticleEmitterNode* m_pEmitter; // +0x04
	SlParticleStyle* m_pStyle; // +0x08
};

// The style changes; their storage comes from the particle library's allocator.
class SeParticleStyleChangeList
{
public:
	SeParticleStyleChangeList() : m_uCount(0), m_uCapacity(0), m_uGrowBy(16) {}

	~SeParticleStyleChangeList()
	{
		if (m_pData != 0)
		{
			g_SlParticleAllocator.m_pFree(m_pData);
			m_pData = 0;
		}
		m_uCount = 0;
		m_uCapacity = 0;
	}

	int Grow();  // 0x00519E70
	void Reserve(unsigned int capacity);  // 0x0051A230

	SeWeakPtr<SeParticleStyleChange> m_pData; // +0x00 (8 bytes)
	unsigned int m_uCount; // +0x08
	unsigned int m_uCapacity; // +0x0C
	unsigned int m_uGrowBy; // +0x10
	unsigned int m_unknown14; // +0x14
	char m_unknown18[0x8];
};
