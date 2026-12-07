#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABB_MinMax.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneTask.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SlSceneDeferredGIShadingTask : public SlSceneTask
{
public:
    void SetGiTexture(SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>);  // 0x0060D9E0
    void Init(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);  // 0x0060EB00
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);  // 0x0060EEF0
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void SetEnableGi(unsigned int);  // 0x0060D450
    void SetEnableGi(unsigned int, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlAABB_MinMax&, const SlSimdMath::SlVector4&);  // 0x0060D590
    SlSceneDeferredGIShadingTask();  // 0x0060D5F0
    int Id() const;  // 0x0060D700
    int Is(unsigned int);  // 0x0060D730
    // ~SlSceneDeferredGIShadingTask();  // 0x0060D780
    void OnRefCount0();  // 0x0060D890
    // SetGiTexture(SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>);  // 0x0060D9E0
    // ~SlSceneDeferredGIShadingTask();  // 0x0060DB90
    void ReleaseTargets();  // 0x0060DBD0
    void RenderGiLight(SlRenderContext&, SlSceneManager*);  // 0x0060DCE0
    void RenderLights(SlRenderContext&, SlSceneManager*);  // 0x0060E9A0 [scored]
    void Process(SlRenderContext&, SlSceneManager*);  // 0x0060EA60 [fp-callees]
    // Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, c
    // SetTargets;

    SlResPtr<SlMaterial2 > m_material; // +0x108
    SlResPtr<SlTexture > m_giTexture0; // +0x10C
    SlResPtr<SlTexture > m_giTexture1; // +0x110
    SlResPtr<SlTexture > m_giTexture2; // +0x114
    SlSimdMath::SlVector4 m_vectorA; // +0x120
    SlSimdMath::SlVector4 m_vectorB; // +0x130
    float m_unknown140; // +0x140
    unsigned int m_giEnabled; // +0x144
    float m_unknown148; // +0x148
    float m_unknown14C; // +0x14C
    SlAABB_MinMax m_box; // +0x150
    SlSimdMath::SlVector4 m_vectorC; // +0x170
};
