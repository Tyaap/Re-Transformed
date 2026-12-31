// The SE_RTTI registrations of DynamicObject.cpp.

#include "Libraries/Race/Source/DynamicObject.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/DynamicObjectManager.h"

SE_RTTI_DEFINE(DynamicObjectDefinitionNode, SeDefinitionTransformNode, DynamicObjectManager);  // 0x00EA4398
SE_RTTI_DEFINE(DynamicObjectInstanceNode, SeInstanceTransformNode, DynamicObjectManager);  // 0x00EB9760
