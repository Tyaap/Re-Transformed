// The SE_RTTI registrations of SeNodeBase_ExtraData.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeNodeBase_ExtraData.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeExtraData::m_SE_RTTI("SeExtraData", 0, "SeExtraData", 0, 0x40, 0, 0, static_cast<SeBaseClass*>(0),
	&SeCreateObject<SeExtraData>, &SePlacementNew<SeExtraData>, &RttiSlRegisterHandler<SeExtraData>, &RttiOnCreateObjectFromFile<SeExtraData>);  // 0x00EAEC38
