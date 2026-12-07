// The SE_RTTI registrations of SeNodeBase.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeNodeBase::m_SE_RTTI("SeNodeBase", 0, "SeNodeBase", 0, 0x40, 0, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeNodeBase>, &SePlacementNew<SeNodeBase>, &RttiSlRegisterHandler<SeNodeBase>, &RttiOnCreateObjectFromFile<SeNodeBase>);  // 0x00EAE9D8
