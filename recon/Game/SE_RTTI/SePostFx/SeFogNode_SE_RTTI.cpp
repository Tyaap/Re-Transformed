// The SE_RTTI registrations of SeFogNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SePostFx/Common/SeFogNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI_DEFINE(SeFogDefinitionNode, SeDefinitionNode, SePostFxManager);  // 0x00EB81F8
SE_RTTI_DEFINE(SeFogInstanceNode, SeInstanceNode, SePostFxManager);  // 0x00EAE058
