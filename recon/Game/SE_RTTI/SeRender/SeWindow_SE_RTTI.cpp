// The SE_RTTI registrations of SeWindow.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeWindowManager::m_SE_RTTI("SeWindowManager", &SeManagerBase::m_SE_RTTI, "SeWindowManager", reinterpret_cast<SeManagerBase**>(&SeWindowManager::ms_pSE_RTTI_SINGLETON), sizeof(SeWindowManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeWindowManager>, &SePlacementNew<SeWindowManager>, &RttiSlRegisterHandler<SeWindowManager>, &RttiOnCreateObjectFromFile<SeWindowManager>);  // 0x00EB35E0
SE_RTTI SeWindowNode::m_SE_RTTI("SeWindowNode", &SeInstanceNode::m_SE_RTTI, "SeWindowNode", reinterpret_cast<SeManagerBase**>(&SeWindowManager::ms_pSE_RTTI_SINGLETON), sizeof(SeWindowNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeWindowNode>, &SePlacementNew<SeWindowNode>, &RttiSlRegisterHandler<SeWindowNode>, &RttiOnCreateObjectFromFile<SeWindowNode>);  // 0x00EB7610
