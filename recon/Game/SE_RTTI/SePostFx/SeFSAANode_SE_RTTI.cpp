// The SE_RTTI registrations of SeFSAANode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SePostFx/Common/SeFSAANode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI_DEFINE(SeFSAADefinitionNode, SeDefinitionNode, SePostFxManager);  // 0x00EB7150
SE_RTTI_DEFINE(SeFSAAInstanceNode, SeInstanceNode, SePostFxManager);  // 0x00EB8920
