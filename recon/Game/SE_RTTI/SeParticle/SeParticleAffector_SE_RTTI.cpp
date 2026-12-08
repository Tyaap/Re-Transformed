// The SE_RTTI registrations of SeParticleAffector.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeDefinitionParticleAffectorNode::m_SE_RTTI("SeDefinitionParticleAffectorNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionParticleAffectorNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionParticleAffectorNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleAffectorNode>, &SePlacementNew<SeDefinitionParticleAffectorNode>, &RttiSlRegisterHandler<SeDefinitionParticleAffectorNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleAffectorNode>);  // 0x00EAAC18
SE_RTTI SeInstanceParticleAffectorNode::m_SE_RTTI("SeInstanceParticleAffectorNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceParticleAffectorNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceParticleAffectorNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceParticleAffectorNode>, &SePlacementNew<SeInstanceParticleAffectorNode>, &RttiSlRegisterHandler<SeInstanceParticleAffectorNode>, &RttiOnCreateObjectFromFile<SeInstanceParticleAffectorNode>);  // 0x00EB3D00
