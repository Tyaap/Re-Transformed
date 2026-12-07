#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "Libraries/Race/Source/DynamicSoundBankTypes.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

// base SlAudio_WwiseCallBackObject at +0x4
class DynamicSoundBank : public DynamicGameLoader, public SlAudio_WwiseCallBackObject
{
public:
    virtual ~DynamicSoundBank(); // 0x008BFE20
    virtual void GatherResources() override; // 0x008BFA00

    virtual void OnCallBack(unsigned int, int, unsigned int *, float *);
    DynamicSoundBank();
    DynamicSoundBankSound * FindSound(unsigned int);  // no PC copy (in line in LoadAllSounds, UnloadAllSounds and OnCallBack)
    void LoadSound(unsigned int);  // no PC copy (in line in LoadAllSounds)
    void UnloadSound(unsigned int);  // no PC copy (in line in UnloadAllSounds)

    // DynamicSoundBank();  // 0x008BFA30
    void LoadAllSounds();  // 0x008BFA80
    void UnloadAllSounds();  // 0x008BFAF0
    // ~DynamicSoundBank();  // 0x008BFC10
    void AddSound(const char*);  // 0x008BFD10

    Se_TDataArray<DynamicSoundBankSound > m_sounds; // +0x8
    char m_unknown20[0x8];
    const char * m_pBankName; // +0x28
};
