// The SE_RTTI registrations of SeParticleReference.cpp.

#include "SeParticle/Common/SeParticleReference_Attributes.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeDefinitionParticleReferenceNode::m_SE_RTTI("SeDefinitionParticleReferenceNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionParticleReferenceNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionParticleReferenceNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleReferenceNode>, &SePlacementNew<SeDefinitionParticleReferenceNode>, &RttiSlRegisterHandler<SeDefinitionParticleReferenceNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleReferenceNode>);  // 0x00EB03F8
SE_RTTI SeInstanceParticleReferenceNode::m_SE_RTTI("SeInstanceParticleReferenceNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceParticleReferenceNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceParticleReferenceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceParticleReferenceNode>, &SePlacementNew<SeInstanceParticleReferenceNode>, &RttiSlRegisterHandler<SeInstanceParticleReferenceNode>, &RttiOnCreateObjectFromFile<SeInstanceParticleReferenceNode>);  // 0x00EA5B58
