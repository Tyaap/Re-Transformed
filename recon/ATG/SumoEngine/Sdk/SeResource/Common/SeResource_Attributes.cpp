// SeResource_Attributes.cpp: split from SeResource.cpp (the Wii U object SeResource_Attributes holds these functions).
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeFile.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeWorkspace/Common/SeProject.h"

#include "SeResource/Common/SeResource.h"

#include "SeWorkspace/Common/SeWorkspace.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

void SeResourceManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x005638A0
{
	m_SE_RTTI.m_pszCategory = "File";
}
