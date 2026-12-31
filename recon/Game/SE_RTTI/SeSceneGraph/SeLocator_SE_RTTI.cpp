// The SE_RTTI registrations of SeLocator.cpp.

#include "SeSceneGraph/Common/SeLocator.h"
#include "SeSceneGraph/Common/SeLocatorManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeLocatorManager, SeManagerBase, SeLocatorManager);  // 0x00EAE518
SE_RTTI_DEFINE(SeDefinitionLocatorNode, SeDefinitionTransformNode, SeLocatorManager);  // 0x00EA6E58
SE_RTTI_DEFINE(SeInstanceLocatorNode, SeInstanceTransformNode, SeLocatorManager);  // 0x00EBD068
