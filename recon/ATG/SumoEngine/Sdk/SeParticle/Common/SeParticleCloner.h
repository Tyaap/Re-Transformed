#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeParticleClonerMap.h"

class SeInstanceNode;
class SeInstanceTransformNode;

class SeParticleCloner
{
public:
	~SeParticleCloner();  // 0x00518A90
	void Flush();  // 0x00518370
	bool Instance(unsigned int hash, SePtr<SeInstanceTransformNode>& clone, SeInstanceNode* parent);  // 0x005185D0

	SeParticleClonerMap m_map; // +0x0
};
