#pragma once
// Hand-written. The particle affector nodes' destructors are empty and inline in the PC build:
// the deleting destructor at 0x00402CB0 stores SeInstanceParticleAffectorNode's vtable and calls
// ~SeInstanceTransformNode directly, and the Turbulance / Basic / Collision nodes' deleting
// destructors are folded into it (their own vtable store is dead). Every file that destroys an
// affector node includes this.
#include "SeParticle/Common/SeParticleAffector.h"

inline SeDefinitionParticleAffectorNode::~SeDefinitionParticleAffectorNode()
{
}

inline SeInstanceParticleAffectorNode::~SeInstanceParticleAffectorNode()
{
}
