#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeDefinitionParticleReferenceNode : public SeDefinitionTransformNode
{
public:
    int FixupPointers();
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    virtual ~SeDefinitionParticleReferenceNode();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EB03F8
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00516130
    SeDefinitionParticleReferenceNode();  // 0x00516B00
    // GetSE_RTTI() const;  // 0x00516B50
    // GetManager() const;  // 0x00516B60
    // GetManagerListVisible();  // 0x00516B80
    // GetMetaFileSerialise() const;  // 0x00516B90
    // SetMetaFileSerialise(unsigned int);  // 0x00516BA0
    void SetReferenceSystem(SePtr<SeGraphNode > const&);  // 0x00516BB0
    int OnScheduledForDeletion();  // 0x00516C30
    SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int);  // 0x00517180
    // FixupPointers;  // 0x00517260 [log-string]
    int OnPostLoadResolve();  // 0x00517D90

    SlStringT<char> m_referenceSystemName; // +0xD0
    SePtr<SeGraphNode > m_referenceSystem; // +0xF0
    unsigned int m_hash; // +0xF8
    unsigned int m_unknownFC; // +0xFC
};
