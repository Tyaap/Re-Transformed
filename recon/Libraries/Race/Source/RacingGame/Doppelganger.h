#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class Racer;
class RacerInfo;
class SeInstanceNode;
class SeInstanceNodeVapourTrail;
class SeInstanceTransformNode;
class SlMaterial2;
class SlRenderContext;
namespace SlSimdMath { class SlVector4; }

class Doppelganger
{
public:
    void RecurseSetMaterial_Task(SlRenderContext &, const SePtr<SeInstanceNode> &, const SlResPtr<SlMaterial2> &, const SlResPtr<SlMaterial2> &, unsigned int);  // 0x008D2F40
    void Hide();  // 0x008D27A0
    void Update(SlSimdMath::SlMatrix4&, int, unsigned int);  // 0x008D2800
    Doppelganger();  // 0x008D2AC0
    ~Doppelganger();  // 0x008D2B80
    void InitTrail();  // 0x008D2C50
    void SetVisibility();  // 0x008D2EB0
    void RecurseSetMaterial_Task(SlRenderContext&, const void*, const void*, const void*, unsigned int);  // 0x008D2F40
    void SetModelVisuals_Task(SlRenderContext&, void*);  // 0x008D3230
    void CleanupAssets_Task(SlRenderContext&, void*);  // 0x008D33E0
    void Exorcise();  // 0x008D3590
    void Reset();  // 0x008D36E0
    void CreateAssets_Task(SlRenderContext&, void*);  // 0x008D36F0
    void Summon(unsigned int);  // 0x008D3B40 [callgraph2]

    SePtr<SeInstanceTransformNode > m_models[3]; // +0x0
    SePtr<SeInstanceNodeVapourTrail > m_trail; // +0x18
    Racer * m_pOwner; // +0x20
    int m_model; // +0x24
    SlSimdMath::SlVector4 m_position; // +0x30
    SlSimdMath::SlMatrix4 m_matrix; // +0x40
    RacerInfo * m_pRacer; // +0x80
    SlResPtr<SlMaterial2 > m_bumpMaterial; // +0x84
    SlResPtr<SlMaterial2 > m_flatMaterial; // +0x88
};
