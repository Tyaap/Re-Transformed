// The SE_RTTI registrations of SeAnimationNodes.cpp.

#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeAnimation/Common/SeAnimationManager.h"

SE_RTTI_DEFINE(SeInstanceAnimatorNode, SeInstanceTransformNode, SeAnimationManager);  // 0x00EA4130
SE_RTTI_DEFINE(SeDefinitionAnimatorNode, SeDefinitionTransformNode, SeAnimationManager);  // 0x00EA04A8
