// The SE_RTTI registrations of SeTexture_Tasks.cpp.

#include "SeRender/Common/SeTextureManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeTextureManager::m_SE_RTTI("SeTextureManager", &SeManagerBase::m_SE_RTTI, "SeTextureManager", reinterpret_cast<SeManagerBase**>(&SeTextureManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeTextureManager>, &SePlacementNew<SeTextureManager>, &RttiSlRegisterHandler<SeTextureManager>, &RttiOnCreateObjectFromFile<SeTextureManager>);  // 0x00EB9E80
