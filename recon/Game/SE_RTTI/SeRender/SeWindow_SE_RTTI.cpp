// The SE_RTTI registrations of SeWindow.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeWindowManager, SeManagerBase, SeWindowManager);  // 0x00EB35E0
SE_RTTI_DEFINE(SeWindowNode, SeInstanceNode, SeWindowManager);  // 0x00EB7610
