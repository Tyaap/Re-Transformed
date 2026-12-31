#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "DynamicSoundBankTypes.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

// base SlAudio_WwiseCallBackObject at +0x4
class DynamicSoundBank : public DynamicGameLoader, public SlAudio_WwiseCallBackObject
{
public:
	virtual ~DynamicSoundBank(); // 0x008BFE20
	virtual void GatherResources() override; // 0x008BFA00

	virtual void OnCallBack(unsigned int bankId, int type, unsigned int*, float*);
	DynamicSoundBank();  // 0x008BFA30
	DynamicSoundBankSound* FindSound(unsigned int eventId);
	void LoadSound(unsigned int eventId);
	void UnloadSound(unsigned int eventId);

	void LoadAllSounds();  // 0x008BFA80
	void UnloadAllSounds();  // 0x008BFAF0
	void AddSound(const char* name);  // 0x008BFD10

	Se_TDataArray<DynamicSoundBankSound> m_sounds; // +0x8
	char m_unknown20[0x8];
	const char* m_pBankName; // +0x28
};
