// The SE_RTTI registrations of SeShadow.cpp.

#include "SeRender/Common/SeDefinitionShadowNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeRender/Common/SeShadow.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeShadowManager, SeManagerBase, SeShadowManager);  // 0x00EB3F60
SE_RTTI_DEFINE(SeDefinitionShadowNode, SeDefinitionTransformNode, SeShadowManager);  // 0x00E9E108
SE_RTTI_DEFINE(SeInstanceShadowNode, SeInstanceTransformNode, SeShadowManager);  // 0x00E9B3E0
