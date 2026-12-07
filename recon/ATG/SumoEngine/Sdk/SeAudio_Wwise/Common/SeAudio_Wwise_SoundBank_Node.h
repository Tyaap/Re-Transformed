#pragma once
// The classes of SeAudio_Wwise_SoundBank_Node.cpp and the data it defines for other files.
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_SoundBank_DefinitionNode : public SeDefinitionTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA9B78
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F63E0
    SeAudio_Wwise_SoundBank_DefinitionNode();  // 0x004F8430
    // GetSE_RTTI() const;  // 0x004F8540
    // GetManager() const;  // 0x004F8550
    // GetManagerListVisible();  // 0x004F8570
    // GetMetaFileSerialise() const;  // 0x004F8580
    // SetMetaFileSerialise(unsigned int);  // 0x004F8590
    SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int);  // 0x004F8C40
};

class SeManagerBase;
class SoundBankCallback;

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_SoundBank_InstanceNode : public SeInstanceTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    void CleanUp();  // no PC copy (in line at every call)
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA24B0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6720
    int OnCreatedObjectFromFile();  // 0x004F6E40
    void OnUnloaded();  // 0x004F8340
    int IsReady();  // 0x004F8370
    SeManagerBase* GetManager() const;  // 0x004F8410
    void StripBankName();  // 0x004F85A0
    SeAudio_Wwise_SoundBank_InstanceNode();  // 0x004F8600
    // GetSE_RTTI() const;  // 0x004F8730
    // GetManagerListVisible();  // 0x004F8740
    // GetMetaFileSerialise() const;  // 0x004F8750
    // SetMetaFileSerialise(unsigned int);  // 0x004F8760
    ~SeAudio_Wwise_SoundBank_InstanceNode();  // 0x004F8770
    void OnDelete();  // 0x004F8840
    int OnScheduledForDeletion();  // 0x004F88A0
    void Load();  // 0x004F8900
    void UnLoad();  // 0x004F8990
    // ~SeAudio_Wwise_SoundBank_InstanceNode();  // 0x004F8C00

    int m_state; // +0x160
    SlStringT<char> m_bankName; // +0x164
    SlStringT<char> m_strippedName; // +0x184
    unsigned int m_bankId; // +0x1A4
    unsigned int m_bankFlags; // +0x1A8
    SeWeakPtr<SoundBankCallback > m_pCallback; // +0x1AC
    unsigned int m_unknown1B4; // +0x1B4
    unsigned int m_unknown1B8; // +0x1B8
    unsigned int m_unknown1BC; // +0x1BC
};

// Base class given by hand (docs/Overrides.csv).
class SoundBankCallback : public SlAudio_WwiseCallBackObject
{
public:
    SoundBankCallback() : m_pBank(0) {}
    void OnCallBack(unsigned int, int, unsigned int*, float*);  // 0x004F8390

    SeAudio_Wwise_SoundBank_InstanceNode * m_pBank; // +0x4
};
