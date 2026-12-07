#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/SumoNet/SumoNet/SoundInputMgr.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Camera/SlSharedFloats.h"

void SoundInputMgr::SetVolume(float volume)
{
	const unsigned int gameObject = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[0];
	SlAudio_Wwise::SetRTPCValue("VOIPVolume", volume, gameObject);
	m_volume = volume;
}

float SoundInputMgr::GetVolume()
{
	return m_volume;
}

// the manager starts with the default volume (0.75, a float shared with the camera tuning)

SoundInputMgr::SoundInputMgr()
	: m_volume(g_SlSharedFloat_0_75)
{
}

SoundInputMgr* SoundInputMgr::Instance()
{
	static SoundInputMgr instance;                                            // 0x00EEC97C
	return &instance;
}
