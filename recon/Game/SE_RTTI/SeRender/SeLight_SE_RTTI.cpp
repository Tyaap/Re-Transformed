// The SE_RTTI registrations of SeLight.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeRender/Common/SeLight.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(SeLightManager, SeManagerBase, SeLightManager);  // 0x00EB54D0
SE_RTTI_DEFINE(SeDefinitionLightNode, SeDefinitionTransformNode, SeLightManager);  // 0x00EB5E50
SE_RTTI_DEFINE(SeInstanceLightNode, SeInstanceTransformNode, SeLightManager);  // 0x00EA8D38
