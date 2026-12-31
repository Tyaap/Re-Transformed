// The SE_RTTI registrations of SeParticleAffector_Turbulance.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector_Turbulance.h"
#include "SeParticle/Common/SeParticleAffector_Collision.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeParticle/Common/SeParticleAffectorNode.inl"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeParticle/Common/SeParticleAffector.h"

SE_RTTI_DEFINE(SeDefinitionParticleAffectorTurbulanceNode, SeDefinitionParticleAffectorNode, SeParticleManager);  // 0x00E9C940

SE_RTTI_DEFINE(SeInstanceParticleAffectorTurbulanceNode, SeInstanceParticleAffectorNode, SeParticleManager);  // 0x00EAA9B8

SeDefinitionParticleAffectorTurbulanceNode::SeDefinitionParticleAffectorTurbulanceNode()
{
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_magnitude);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_frequency);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_speed);
	SlSimdMath::SlVec::Zero().Store(m_offset);
}
