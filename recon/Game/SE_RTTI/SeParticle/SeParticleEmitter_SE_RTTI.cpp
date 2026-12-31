// The SE_RTTI registrations of SeParticleEmitter.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(SeDefinitionParticleEmitterNode, SeDefinitionTransformNode, SeParticleManager);  // 0x00EBBB08
SE_RTTI_DEFINE(SeInstanceParticleEmitterNode, SeInstanceTransformNode, SeParticleManager);  // 0x00EA4AB8
