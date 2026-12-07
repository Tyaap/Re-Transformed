#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;

// Base class given by hand (docs/Overrides.csv).
class SlSceneCopyRenderTargetTask : public SlSceneTask
{
public:
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void Init(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    int Id() const;
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    SlSceneCopyRenderTargetTask();  // 0x0064ABD0
    // Id() const;  // 0x0064AC60
    int Is(unsigned int);  // 0x0064AC90
    void OnRefCount0();  // 0x0064ACE0
    // ~SlSceneCopyRenderTargetTask();  // 0x0064AD70
    void ReleaseRenderTargetsForResize();  // 0x0064AE20 [file-fp]
    void Process(SlRenderContext&, SlSceneManager*);  // 0x0064AEF0
    // Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064B210
    // SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064B490

    SlResPtr<SlMaterial2> m_material; // +0x108
};
