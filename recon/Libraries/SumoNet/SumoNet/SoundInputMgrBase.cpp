#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileHandle.h"
#include "Libraries/SumoNet/SumoNet/SoundInput.h"

#include "Libraries/SumoNet/SumoNet/SoundInputMgr.h"
#include "Libraries/SumoNet/SumoNet/SoundInputMgrBase.h"
#include "SlFile/Common/SlFileJobList.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"
#include <AK/Plugin/AkAudioInputSourceFactory.h>

SoundInput* SoundInputMgrBase_FindDevice(const SoundInputMgrBase* manager, int id);   // 0x0048B2D0 (the id in EDI)

namespace
{
	// the plug-in asks for its input's format
	void GetFormatCallback(AkPlayingID playingId, AkAudioFormat& format)
	{
		SoundInputBase* const input = SoundInputMgrBase_FindDevice(SoundInputMgr::Instance(), playingId);
		if (input != 0)
		{
			input->GetFormatCallback(format);
		}
	}

	// the plug-in asks for samples: none given yet; with no input the buffer fails
	// (AK_Fail)
	// kept: the plug-in callback, a real function of the original
	void ExecuteCallback(AkPlayingID playingId, AkAudioBuffer* buffer)
	{
		buffer->uValidFrames = 0;
		SoundInputBase* const input = SoundInputMgrBase_FindDevice(SoundInputMgr::Instance(), playingId);
		if (input == 0)
		{
			buffer->eState = AK_Fail;
			return;
		}
		input->Execute(buffer);
		buffer->eState = buffer->uValidFrames > 0 ? AK_DataReady : AK_NoDataReady;
	}
}

// the input registered for the playing id (in EDI), else the first registered one
SoundInput* SoundInputMgrBase_FindDevice(const SoundInputMgrBase* manager, int id)
{
	for (int i = 0; i < 4; ++i)
	{
		SoundInput* const input = manager->m_slots[i].m_pInput;
		if (input != 0 && input->m_playingId == id)
		{
			return manager->m_slots[i].m_pInput;
		}
	}
	for (int i = 0; i < 4; ++i)
	{
		if (manager->m_slots[i].m_pInput != 0)
		{
			return manager->m_slots[i].m_pInput;
		}
	}
	return 0;
}

unsigned int SoundInputMgrBase::GetMicDeviceID(unsigned int index)
{
	return m_slots[index].m_data;
}

float SoundInputMgrBase::GetVolume()
{
	return 75.0f;
}

// no inputs; the audio input plug-in's callbacks set
bool SoundInputMgrBase::Initialize()
{
	m_slots[0].m_pInput = 0;
	m_slots[0].m_data = 0;
	m_slots[1].m_pInput = 0;
	m_slots[1].m_data = 0;
	m_slots[2].m_pInput = 0;
	m_slots[2].m_data = 0;
	m_slots[3].m_pInput = 0;
	m_slots[3].m_data = 0;
	SetAudioInputCallbacks(ExecuteCallback, GetFormatCallback);
	return true;
}
