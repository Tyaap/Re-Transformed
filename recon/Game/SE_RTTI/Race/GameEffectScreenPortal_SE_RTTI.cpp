// The SE_RTTI registrations of GameEffectScreenPortal.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/GameEffectScreenPortal.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/Race/Source/GameEffectScreenSplash.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI ScreenPortalDefNode::m_SE_RTTI("ScreenPortalDefNode", &SeDefinitionNode::m_SE_RTTI, "ScreenPortalDefNode", reinterpret_cast<SeManagerBase**>(&ScreenSplashManager::ms_pSE_RTTI_SINGLETON), sizeof(ScreenPortalDefNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<ScreenPortalDefNode>, &SePlacementNew<ScreenPortalDefNode>, &RttiSlRegisterHandler<ScreenPortalDefNode>, &RttiOnCreateObjectFromFile<ScreenPortalDefNode>);  // 0x00EA8158
SE_RTTI ScreenPortalSgNode::m_SE_RTTI("ScreenPortalSgNode", &SeInstanceNode::m_SE_RTTI, "ScreenPortalSgNode", reinterpret_cast<SeManagerBase**>(&ScreenSplashManager::ms_pSE_RTTI_SINGLETON), sizeof(ScreenPortalSgNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<ScreenPortalSgNode>, &SePlacementNew<ScreenPortalSgNode>, &RttiSlRegisterHandler<ScreenPortalSgNode>, &RttiOnCreateObjectFromFile<ScreenPortalSgNode>);  // 0x00EBC228
