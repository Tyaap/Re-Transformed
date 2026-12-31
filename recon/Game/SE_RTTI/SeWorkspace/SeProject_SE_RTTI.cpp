// The SE_RTTI registrations of SeProject.cpp.

#include "SeWorkspace/Common/SeProjectManager.h"
#include "SeWorkspace/Common/SeProject.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeWorkspace/Common/SeProject_Attributes.h"

SE_RTTI_DEFINE(SeProjectManager, SeManagerBase, SeProjectManager);  // 0x00EBB648
SE_RTTI_DEFINE(SeProject, SeDefinitionNode, SeProjectManager);  // 0x00EB7D30
SE_RTTI_DEFINE(SeProjectEnd, SeDefinitionNode, SeProjectManager);  // 0x00E9FB28
