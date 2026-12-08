// The SE_RTTI registrations of SeParticleParams.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleParams.h"
#include "SeParticle/Common/SeInstanceParticleParamsNode.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SeDefinitionParticleParamsNode::m_SE_RTTI("SeDefinitionParticleParamsNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionParticleParamsNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionParticleParamsNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleParamsNode>, &SePlacementNew<SeDefinitionParticleParamsNode>, &RttiSlRegisterHandler<SeDefinitionParticleParamsNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleParamsNode>);  // 0x00EBC6E8
SE_RTTI SeInstanceParticleParamsNode::m_SE_RTTI("SeInstanceParticleParamsNode", &SeInstanceNode::m_SE_RTTI, "SeInstanceParticleParamsNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceParticleParamsNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceParticleParamsNode>, &SePlacementNew<SeInstanceParticleParamsNode>, &RttiSlRegisterHandler<SeInstanceParticleParamsNode>, &RttiOnCreateObjectFromFile<SeInstanceParticleParamsNode>);  // 0x00EA2710
