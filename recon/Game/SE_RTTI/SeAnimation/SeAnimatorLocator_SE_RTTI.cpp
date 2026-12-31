// The SE_RTTI registrations of SeAnimatorLocator.cpp.

#include "SeAnimation/Common/SeAnimatorLocatorManager.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeAnimatorLocatorManager, SeManagerBase, SeAnimatorLocatorManager);  // 0x00E9F408
SE_RTTI_DEFINE(SeDefinitionAnimatorLocatorNode, SeDefinitionTransformNode, SeAnimatorLocatorManager);  // 0x00EB2078
SE_RTTI_DEFINE(SeInstanceAnimatorLocatorNode, SeInstanceTransformNode, SeAnimatorLocatorManager);  // 0x00E9DC48
