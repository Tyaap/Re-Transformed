// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.
#include "SeTimeLineManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlInput/Common/SlGamepad.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SeCore/Common/SeApp.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SeTimeLineManager::SeTimeLineManager()
{
}

SeTimeLineManager* SeTimeLineManager::ms_pSE_RTTI_SINGLETON;                            // 0x00E9A3B8

SE_RTTI* SeTimeLineManager::GetSE_RTTI() const  // 0x00576820
{
	return &SeTimeLineManager::m_SE_RTTI;
}

SE_RTTI* SeTimeLineManager::GetSE_RTTIPtr() const
{
	return &SeTimeLineManager::m_SE_RTTI;
}

SeManagerBase* SeTimeLineManager::GetManager() const  // 0x00576830
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeTimeLineManager::GetManagerListVisible()  // 0x00576850
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeTimeLineManager::GetMetaFileSerialise() const  // 0x00576860
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeTimeLineManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00576870
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x005768C0 folded into FrontEndManager::OnOpen on PC (identical code)
int SeTimeLineManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	return 1;
}
