#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/FixedPoolObjectBase.h"  // hand-written template base

class SeAudio_Wwise_ParamControl_InstanceNode;
class WeaponObject;

class AudioFixedPoolItem : public FixedPoolObjectBase<AudioFixedPoolItem >
{
public:
    virtual void OnCreate(); // 0x00811620
    virtual void OnDestroy(unsigned int); // 0x00811680
    virtual ~AudioFixedPoolItem(); // 0x008116E0

    void SetParent(WeaponObject*);  // 0x008115B0
    void SetOrphaned();  // 0x008115E0
    AudioFixedPoolItem();  // 0x00811610

    SePtr<SeAudio_Wwise_ParamControl_InstanceNode > m_pNode; // +0x4
    WeaponObject * m_pWeapon; // +0xC
    int m_orphaned; // +0x10
};
