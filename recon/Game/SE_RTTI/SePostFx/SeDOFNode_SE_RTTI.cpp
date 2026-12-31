// The SE_RTTI registrations of SeDOFNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SePostFx/Common/SeDOFNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI_DEFINE(SeDOFDefinitionNode, SeDefinitionNode, SePostFxManager);  // 0x00EB1238
SE_RTTI_DEFINE(SeDOFInstanceNode, SeInstanceNode, SePostFxManager);  // 0x00EB4DB0
SE_RTTI_DEFINE(SeDOFTargetDefinitionNode, SeDefinitionNode, SePostFxManager);  // 0x00EAD478
SE_RTTI_DEFINE(SeDOFTargetInstanceNode, SeInstanceTransformNode, SePostFxManager);  // 0x00EABCB8
