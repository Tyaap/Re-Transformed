// The SE_RTTI registrations of SeParticleAffector_Turbulance.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector_Turbulance.h"
#include "SeParticle/Common/SeParticleAffector_Collision.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeParticle/Common/SeParticleAffectorNode.inl"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeParticle/Common/SeParticleAffector.h"

// 0x00402EC0 (out of line for the other files' SeCreateNode)
SeDefinitionParticleAffectorTurbulanceNode::SeDefinitionParticleAffectorTurbulanceNode()
{
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_magnitude);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_frequency);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_speed);
	SlSimdMath::SlVec::Zero().Store(m_offset);
}

SE_RTTI SeDefinitionParticleAffectorTurbulanceNode::m_SE_RTTI("SeDefinitionParticleAffectorTurbulanceNode", &SeDefinitionParticleAffectorNode::m_SE_RTTI, "SeDefinitionParticleAffectorTurbulanceNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), 0x150, 272, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleAffectorTurbulanceNode>, &SePlacementNew<SeDefinitionParticleAffectorTurbulanceNode>, &RttiSlRegisterHandler<SeDefinitionParticleAffectorTurbulanceNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleAffectorTurbulanceNode>);  // 0x00E9C940
SE_RTTI SeInstanceParticleAffectorTurbulanceNode::m_SE_RTTI("SeInstanceParticleAffectorTurbulanceNode", &SeInstanceParticleAffectorNode::m_SE_RTTI, "SeInstanceParticleAffectorTurbulanceNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), 0x180, 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceParticleAffectorTurbulanceNode>, &SePlacementNew<SeInstanceParticleAffectorTurbulanceNode>, &RttiSlRegisterHandler<SeInstanceParticleAffectorTurbulanceNode>, &RttiOnCreateObjectFromFile<SeInstanceParticleAffectorTurbulanceNode>);  // 0x00EAA9B8
