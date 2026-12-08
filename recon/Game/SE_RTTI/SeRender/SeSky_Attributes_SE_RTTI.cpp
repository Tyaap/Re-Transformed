// The SE_RTTI registrations of SeSky_Attributes.cpp.

#include "SeRender/Common/SeSky.h"
#include "SeRender/Common/SeSkyManager.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeSkyManager::m_SE_RTTI("SeSkyManager", &SeManagerBase::m_SE_RTTI, "SeSkyManager", reinterpret_cast<SeManagerBase**>(&SeSkyManager::ms_pSE_RTTI_SINGLETON), sizeof(SeSkyManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeSkyManager>, &SePlacementNew<SeSkyManager>, &RttiSlRegisterHandler<SeSkyManager>, &RttiOnCreateObjectFromFile<SeSkyManager>);  // 0x00EAFA78
SE_RTTI SeDefinitionSkyNode::m_SE_RTTI("SeDefinitionSkyNode", &SeDefinitionEntityNode::m_SE_RTTI, "SeDefinitionSkyNode", reinterpret_cast<SeManagerBase**>(&SeSkyManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionSkyNode), 224, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionSkyNode>, &SePlacementNew<SeDefinitionSkyNode>, &RttiSlRegisterHandler<SeDefinitionSkyNode>, &RttiOnCreateObjectFromFile<SeDefinitionSkyNode>);  // 0x00EAC178
SE_RTTI SeInstanceSkyNode::m_SE_RTTI("SeInstanceSkyNode", &SeInstanceEntityNode::m_SE_RTTI, "SeInstanceSkyNode", reinterpret_cast<SeManagerBase**>(&SeSkyManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceSkyNode), 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceSkyNode>, &SePlacementNew<SeInstanceSkyNode>, &RttiSlRegisterHandler<SeInstanceSkyNode>, &RttiOnCreateObjectFromFile<SeInstanceSkyNode>);  // 0x00EA91F8
