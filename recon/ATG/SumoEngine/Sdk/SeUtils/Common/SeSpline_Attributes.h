#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeSplineManager : public SeManagerBase
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056F200
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402FD0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402FD0
    virtual SeManagerBase * GetManager() const override; // 0x00402FE0
    virtual int GetManagerListVisible() override; // 0x00403000
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403010
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403020

    static SE_RTTI m_SE_RTTI;  // 0x00EAEE98
    static SeSplineManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3C4
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

// No vtable of its own (abstract);
// its virtual function count is unknown.
class SeSplinePoint
{
public:
    void OnRegisterAttributes(SeAttribute*);  // 0x0056F210

    SlSimdMath::SlVector4 m_position; // +0x0
    SlSimdMath::SlVector4 m_normal; // +0x10
    SlSimdMath::SlVector4 m_tangent; // +0x20
    SlSimdMath::SlVector4 m_bitangent; // +0x30
    SlSimdMath::SlVector4 m_tangentH; // +0x40
    float m_roll; // +0x50
};
