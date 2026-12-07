#pragma once
#include "Libraries/Water/Common/WaterWaveTypes.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class Water13SurfaceWavesDefNode : public SeDefinitionNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    void UpdateWaveSet();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EBC488
    // GetSE_RTTI() const;  // 0x00456010
    // GetManager() const;  // 0x00456020
    // GetManagerListVisible();  // 0x00456040
    // GetMetaFileSerialise() const;  // 0x00456050
    // SetMetaFileSerialise(unsigned int);  // 0x00456060
    Water13SurfaceWavesDefNode();  // 0x00456070
    ~Water13SurfaceWavesDefNode();  // 0x00456120
    // ~Water13SurfaceWavesDefNode();  // 0x00456160
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00456170
    int OnPostLoadResolve();  // 0x004573A0
    // UpdateWaveSet();  // 0x004573C0

    Water13WaveSource m_sources[4]; // +0x80
    Water13SurfaceWaves::Definition m_waves; // +0xE0
    char m_unknown13C[0x4];
    unsigned int m_version; // +0x140
    char m_unknown144[0xC]; // up to the class size 0x150
};
