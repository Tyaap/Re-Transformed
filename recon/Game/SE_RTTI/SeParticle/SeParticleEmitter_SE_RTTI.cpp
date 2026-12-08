// The SE_RTTI registrations of SeParticleEmitter.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeDefinitionParticleEmitterNode::m_SE_RTTI("SeDefinitionParticleEmitterNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionParticleEmitterNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionParticleEmitterNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleEmitterNode>, &SePlacementNew<SeDefinitionParticleEmitterNode>, &RttiSlRegisterHandler<SeDefinitionParticleEmitterNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleEmitterNode>);  // 0x00EBBB08
SE_RTTI SeInstanceParticleEmitterNode::m_SE_RTTI("SeInstanceParticleEmitterNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceParticleEmitterNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceParticleEmitterNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceParticleEmitterNode>, &SePlacementNew<SeInstanceParticleEmitterNode>, &RttiSlRegisterHandler<SeInstanceParticleEmitterNode>, &RttiOnCreateObjectFromFile<SeInstanceParticleEmitterNode>);  // 0x00EA4AB8
