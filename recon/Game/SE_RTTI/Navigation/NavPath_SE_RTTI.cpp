// The SE_RTTI registrations of NavPath.cpp.

#include "Libraries/Navigation/Game/Source/NavPath.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Navigation/Game/Source/NavPathManager.h"
#include "SeSceneGraph/Common/SeLocator.h"

SE_RTTI_DEFINE(NavPathDefinitionNode, SeDefinitionEntityNode, NavPathManager);  // 0x00E9D788
SE_RTTI_DEFINE(NavPathInstanceNode, SeInstanceEntityNode, NavPathManager);  // 0x00EA5438
SE_RTTI_DEFINE(NavPathNodeDefinitionNode, SeDefinitionLocatorNode, NavPathManager);  // 0x00EA1FF0
SE_RTTI_DEFINE(NavPathNodeInstanceNode, SeInstanceLocatorNode, NavPathManager);  // 0x00EBCE08
