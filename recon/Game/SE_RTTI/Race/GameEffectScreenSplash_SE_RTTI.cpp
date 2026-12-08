// The SE_RTTI registrations of GameEffectScreenSplash.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/GameEffectScreenSplash.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI ScreenSplashManager::m_SE_RTTI("ScreenSplashManager", &SeManagerBase::m_SE_RTTI, "ScreenSplashManager", reinterpret_cast<SeManagerBase**>(&ScreenSplashManager::ms_pSE_RTTI_SINGLETON), sizeof(ScreenSplashManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<ScreenSplashManager>, &SePlacementNew<ScreenSplashManager>, &RttiSlRegisterHandler<ScreenSplashManager>, &RttiOnCreateObjectFromFile<ScreenSplashManager>);  // 0x00EB5010
SE_RTTI ScreenSplashDefNode::m_SE_RTTI("ScreenSplashDefNode", &SeDefinitionNode::m_SE_RTTI, "ScreenSplashDefNode", reinterpret_cast<SeManagerBase**>(&ScreenSplashManager::ms_pSE_RTTI_SINGLETON), sizeof(ScreenSplashDefNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<ScreenSplashDefNode>, &SePlacementNew<ScreenSplashDefNode>, &RttiSlRegisterHandler<ScreenSplashDefNode>, &RttiOnCreateObjectFromFile<ScreenSplashDefNode>);  // 0x00EB0B18
SE_RTTI ScreenSplashSgNode::m_SE_RTTI("ScreenSplashSgNode", &SeInstanceNode::m_SE_RTTI, "ScreenSplashSgNode", reinterpret_cast<SeManagerBase**>(&ScreenSplashManager::ms_pSE_RTTI_SINGLETON), sizeof(ScreenSplashSgNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<ScreenSplashSgNode>, &SePlacementNew<ScreenSplashSgNode>, &RttiSlRegisterHandler<ScreenSplashSgNode>, &RttiOnCreateObjectFromFile<ScreenSplashSgNode>);  // 0x00EA1670
