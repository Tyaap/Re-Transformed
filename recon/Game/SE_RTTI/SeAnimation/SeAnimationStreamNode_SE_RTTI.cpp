// The SE_RTTI registrations of SeAnimationStreamNode.cpp.

#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeAnimation/Common/SeAnimationManager.h"

SE_RTTI_DEFINE(SeDefinitionAnimationStreamNode, SeDefinitionNode, SeAnimationManager);  // 0x00EA9458
SE_RTTI_DEFINE(SeInstanceAnimationStreamNode, SeInstanceNode, SeAnimationManager);  // 0x00EBD9E8
