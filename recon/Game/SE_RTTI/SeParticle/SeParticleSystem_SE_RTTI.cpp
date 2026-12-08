// The SE_RTTI registrations of SeParticleSystem.cpp.

#include "SeParticle/Common/SeParticleSystem.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeInstanceParticleSystemNode::m_SE_RTTI("SeInstanceParticleSystemNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceParticleSystemNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceParticleSystemNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceParticleSystemNode>, &SePlacementNew<SeInstanceParticleSystemNode>, &RttiSlRegisterHandler<SeInstanceParticleSystemNode>, &RttiOnCreateObjectFromFile<SeInstanceParticleSystemNode>);  // 0x00EAE778
