// The SE_RTTI registrations of SeParticleAffector_Basic.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector_Basic.h"
#include "SeParticle/Common/SeParticleAffector_Basic_Attributes.h"
#include "SeParticle/Common/SeParticleAffector.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeParticle/Common/SeParticleManager.h"

SE_RTTI SeDefinitionParticleAffectorBasicNode::m_SE_RTTI("SeDefinitionParticleAffectorBasicNode", &SeDefinitionParticleAffectorNode::m_SE_RTTI, "SeDefinitionParticleAffectorBasicNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionParticleAffectorBasicNode), 272, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleAffectorBasicNode>, &SePlacementNew<SeDefinitionParticleAffectorBasicNode>, &RttiSlRegisterHandler<SeDefinitionParticleAffectorBasicNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleAffectorBasicNode>);  // 0x00EA3A10
SE_RTTI SeInstanceParticleAffectorBasicNode::m_SE_RTTI("SeInstanceParticleAffectorBasicNode", &SeInstanceParticleAffectorNode::m_SE_RTTI, "SeInstanceParticleAffectorBasicNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceParticleAffectorBasicNode), 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceParticleAffectorBasicNode>, &SePlacementNew<SeInstanceParticleAffectorBasicNode>, &RttiSlRegisterHandler<SeInstanceParticleAffectorBasicNode>, &RttiOnCreateObjectFromFile<SeInstanceParticleAffectorBasicNode>);  // 0x00EA77D8
