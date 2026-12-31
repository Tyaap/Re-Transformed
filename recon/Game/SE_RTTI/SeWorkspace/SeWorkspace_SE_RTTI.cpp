// The SE_RTTI registrations of SeWorkspace.cpp.

#include "SeWorkspace/Common/SeWorkspaceManager.h"
#include "SeWorkspace/Common/SeWorkspace.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeWorkspace/Common/SeWorkspace_Attributes.h"

SE_RTTI_DEFINE(SeWorkspaceManager, SeManagerBase, SeWorkspaceManager);  // 0x00EBCBA8
SE_RTTI_DEFINE(SeWorkspace, SeDefinitionNode, SeWorkspaceManager);  // 0x00EA18D0
SE_RTTI_DEFINE(SeWorkspaceEnd, SeDefinitionNode, SeWorkspaceManager);  // 0x00EB0658
