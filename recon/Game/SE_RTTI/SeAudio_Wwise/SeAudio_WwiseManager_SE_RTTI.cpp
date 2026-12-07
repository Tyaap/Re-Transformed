// The SE_RTTI registrations of SeAudio_WwiseManager.cpp.

#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeAudio_WwiseManager::m_SE_RTTI("SeAudio_WwiseManager", &SeManagerBase::m_SE_RTTI, "SeAudio_WwiseManager", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), 0x1C0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeAudio_WwiseManager>, &SePlacementNew<SeAudio_WwiseManager>, &RttiSlRegisterHandler<SeAudio_WwiseManager>, &RttiOnCreateObjectFromFile<SeAudio_WwiseManager>);  // 0x00E9BD60
