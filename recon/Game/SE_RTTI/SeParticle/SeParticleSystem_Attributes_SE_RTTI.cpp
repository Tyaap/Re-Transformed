// The SE_RTTI registrations of SeParticleSystem_Attributes.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeDefinitionParticleSystemNode::m_SE_RTTI("SeDefinitionParticleSystemNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionParticleSystemNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionParticleSystemNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleSystemNode>, &SePlacementNew<SeDefinitionParticleSystemNode>, &RttiSlRegisterHandler<SeDefinitionParticleSystemNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleSystemNode>);  // 0x00E9F668
