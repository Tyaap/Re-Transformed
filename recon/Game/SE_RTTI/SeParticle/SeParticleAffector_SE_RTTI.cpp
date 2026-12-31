// The SE_RTTI registrations of SeParticleAffector.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(SeDefinitionParticleAffectorNode, SeDefinitionTransformNode, SeParticleManager);  // 0x00EAAC18
SE_RTTI_DEFINE(SeInstanceParticleAffectorNode, SeInstanceTransformNode, SeParticleManager);  // 0x00EB3D00
