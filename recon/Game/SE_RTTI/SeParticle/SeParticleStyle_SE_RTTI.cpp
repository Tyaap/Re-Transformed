// The SE_RTTI registrations of SeParticleStyle.cpp.

#include "SeParticle/Common/SeParticleStyle.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

SE_RTTI SeDefinitionParticleStyleNode::m_SE_RTTI("SeDefinitionParticleStyleNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionParticleStyleNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionParticleStyleNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleStyleNode>, &SePlacementNew<SeDefinitionParticleStyleNode>, &RttiSlRegisterHandler<SeDefinitionParticleStyleNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleStyleNode>);  // 0x00EB60B0
