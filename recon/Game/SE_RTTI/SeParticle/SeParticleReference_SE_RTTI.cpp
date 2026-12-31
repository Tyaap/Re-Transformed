// The SE_RTTI registrations of SeParticleReference.cpp.

#include "SeParticle/Common/SeParticleReference_Attributes.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(SeDefinitionParticleReferenceNode, SeDefinitionTransformNode, SeParticleManager);  // 0x00EB03F8
SE_RTTI_DEFINE(SeInstanceParticleReferenceNode, SeInstanceTransformNode, SeParticleManager);  // 0x00EA5B58
