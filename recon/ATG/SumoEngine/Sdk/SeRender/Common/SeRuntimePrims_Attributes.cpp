// SeRuntimePrims_Attributes.cpp: split from SeRuntimePrims.cpp (the Wii U object SeRuntimePrims_Attributes holds these functions).
#include "SePrimManager.h"

#include "SeRender/Common/SeMaterial.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

// not shown in the editor

void SePrimManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
}
