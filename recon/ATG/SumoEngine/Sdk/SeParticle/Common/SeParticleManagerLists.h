#pragma once
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
// Hand-written: the lists of the particle manager (and the same node list on the window manager).
//
// Not verified against the running game. Guessed: the class names.
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRefArray.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include <string.h>

class SeDefinitionParticleEmitterNode;
class SeGraphNode;
class SeInstanceParticleSystemNode;
class SeNodeBase;

#include "SlParticle/Common/SlParticleAllocator.h"

// A style changed on an emitter: applied at the frame's end.
class SlParticleStyle;

struct SeParticleStyleChange
{
	SeGraphNode* m_pSystemNode;                   // +0x00
	SeDefinitionParticleEmitterNode* m_pEmitter;  // +0x04
	SlParticleStyle* m_pStyle;                      // +0x08
};

// The style changes; storage from the particle library, otherwise as a SePointerArray.
class SeParticleStyleChangeList
{
public:
	SeParticleStyleChangeList() : m_uCount(0), m_uCapacity(0), m_uGrowBy(0x10) {}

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

	int Grow();                                     // 0x00519E70
	void Reserve(unsigned int capacity);            // 0x0051A230

	SeWeakPtr<SeParticleStyleChange> m_pData; // +0x00 (8 bytes)
	unsigned int m_uCount;              // +0x08
	unsigned int m_uCapacity;           // +0x0C
	unsigned int m_uGrowBy;             // +0x10
	unsigned int m_unknown14;          // +0x14
	char m_unknown18[0x8];
};
