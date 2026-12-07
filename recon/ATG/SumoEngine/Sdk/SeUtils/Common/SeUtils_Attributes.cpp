// SeUtils_Attributes.cpp: split from SeUtilsManager.cpp (the Wii U object SeUtils_Attributes holds these functions).
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeUtilsManager.h"
#include "SeRender/Common/SeWindow.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlUtils/Common/SlUtilsAllocator.h"
#include <new>
#include <string.h>
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeGlobalNodeStateDirtyFlags_v2.h"

void SeUtilsManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00577600
{
	m_SE_RTTI.m_pszCategory = "Utils";
}
