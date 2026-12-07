// SeEntityShadow_Attributes.cpp: split from SeEntityShadow.cpp (the Wii U object SeEntityShadow_Attributes holds these functions).
#include "SeRender/Common/SeEntityShadow.h"
#include "SeEntityShadowManager.h"

#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

void SeEntityShadowManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0054C220
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}
