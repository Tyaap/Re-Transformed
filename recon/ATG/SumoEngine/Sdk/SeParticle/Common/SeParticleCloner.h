#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeParticleClonerMap.h"

class SeInstanceNode;
class SeInstanceTransformNode;

class SeParticleCloner
{
public:
    ~SeParticleCloner();
    void Clear();  // 0x00518370
    bool Instance(unsigned int, SePtr<SeInstanceTransformNode >&, SeInstanceNode*);  // 0x005185D0 [scored]
    // ~SeParticleCloner();  // 0x00518A90

    SeParticleClonerMap m_map; // +0x0
};
