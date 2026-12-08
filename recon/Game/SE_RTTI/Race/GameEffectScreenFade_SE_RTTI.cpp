// The SE_RTTI registrations of GameEffectScreenFade.cpp.

#include "Libraries/Race/Source/GameEffectScreenFade.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/Race/Source/GameEffectScreenSplash.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI ASNDefinitionScreenFadeNode::m_SE_RTTI("ASNDefinitionScreenFadeNode", &SeDefinitionNode::m_SE_RTTI, "ASNDefinitionScreenFadeNode", reinterpret_cast<SeManagerBase**>(&ScreenSplashManager::ms_pSE_RTTI_SINGLETON), sizeof(ASNDefinitionScreenFadeNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<ASNDefinitionScreenFadeNode>, &SePlacementNew<ASNDefinitionScreenFadeNode>, &RttiSlRegisterHandler<ASNDefinitionScreenFadeNode>, &RttiOnCreateObjectFromFile<ASNDefinitionScreenFadeNode>);  // 0x00EA8618
SE_RTTI ASNInstanceScreenFadeNode::m_SE_RTTI("ASNInstanceScreenFadeNode", &SeInstanceNode::m_SE_RTTI, "ASNInstanceScreenFadeNode", reinterpret_cast<SeManagerBase**>(&ScreenSplashManager::ms_pSE_RTTI_SINGLETON), sizeof(ASNInstanceScreenFadeNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<ASNInstanceScreenFadeNode>, &SePlacementNew<ASNInstanceScreenFadeNode>, &RttiSlRegisterHandler<ASNInstanceScreenFadeNode>, &RttiOnCreateObjectFromFile<ASNInstanceScreenFadeNode>);  // 0x00EB7870
