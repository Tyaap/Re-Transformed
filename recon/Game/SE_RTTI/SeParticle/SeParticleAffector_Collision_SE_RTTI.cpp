// The SE_RTTI registrations of SeParticleAffector_Collision.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector_Collision.h"
#include "SeParticle/Common/SeParticleAffector_Collision_Attributes.h"
#include "SeParticle/Common/SeParticleAffector.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeParticle/Common/SeParticleAffectorNode.inl"
#include "SeParticle/Common/SeParticleManager.h"

// 0x00402DB0 (out of line for the other files' SeCreateNode)
SeDefinitionParticleAffectorCollisionNode::SeDefinitionParticleAffectorCollisionNode()
{
	m_sphereRadius = 1.0f;
	m_shape = 0;
	m_unknown11C = 0.0f;
	m_response = 0;
	SlSimdMath::SlVec(_mm_setr_ps(-0.5f, -0.5f, 0.5f, 0.5f)).Store(m_planeRect);
}

SE_RTTI SeDefinitionParticleAffectorCollisionNode::m_SE_RTTI("SeDefinitionParticleAffectorCollisionNode", &SeDefinitionParticleAffectorNode::m_SE_RTTI, "SeDefinitionParticleAffectorCollisionNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), 0x130, 272, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionParticleAffectorCollisionNode>, &SePlacementNew<SeDefinitionParticleAffectorCollisionNode>, &RttiSlRegisterHandler<SeDefinitionParticleAffectorCollisionNode>, &RttiOnCreateObjectFromFile<SeDefinitionParticleAffectorCollisionNode>);  // 0x00EA0968
SE_RTTI SeInstanceParticleAffectorCollisionNode::m_SE_RTTI("SeInstanceParticleAffectorCollisionNode", &SeInstanceParticleAffectorNode::m_SE_RTTI, "SeInstanceParticleAffectorCollisionNode", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), 0x180, 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceParticleAffectorCollisionNode>, &SePlacementNew<SeInstanceParticleAffectorCollisionNode>, &RttiSlRegisterHandler<SeInstanceParticleAffectorCollisionNode>, &RttiOnCreateObjectFromFile<SeInstanceParticleAffectorCollisionNode>);  // 0x00E9B8A0
