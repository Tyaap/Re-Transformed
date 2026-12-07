// SePostFxManager.cpp: split from SePostFx_Attributes.cpp (the Wii U object SePostFxManager holds these functions).
#include "SeCore/Common/SeApp.h"
#include "SePostFxManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SePostFxManager::SePostFxManager()
{
	m_iPriority = 40;
}

void SePostFxManager::OnPostManagersInitialised()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
}
