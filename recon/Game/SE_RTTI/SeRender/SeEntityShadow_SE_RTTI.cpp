// The SE_RTTI registrations of SeEntityShadow.cpp.

#include "SeRender/Common/SeEntityShadow.h"
#include "SeRender/Common/SeEntityShadowManager.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeEntityShadowManager, SeManagerBase, SeEntityShadowManager);  // 0x00EACD58
SE_RTTI_DEFINE(SeDefinitionEntityShadowNode, SeDefinitionEntityNode, SeEntityShadowManager);  // 0x00E9ACB8
SE_RTTI_DEFINE(SeInstanceEntityShadowNode, SeInstanceEntityNode, SeEntityShadowManager);  // 0x00EA0248
