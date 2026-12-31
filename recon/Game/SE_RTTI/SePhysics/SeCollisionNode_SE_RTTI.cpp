// The SE_RTTI registrations of SeCollisionNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SePhysics/Common/SeCollisionNode.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(SeDefinitionCollisionNode, SeDefinitionTransformNode, SePhysicsManager);  // 0x00EA8878
SE_RTTI_DEFINE(SeInstanceCollisionNode, SeInstanceTransformNode, SePhysicsManager);  // 0x00EA9918
