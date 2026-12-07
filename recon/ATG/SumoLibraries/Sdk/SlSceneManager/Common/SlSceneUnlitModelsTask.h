#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlRenderContext;
class SlSceneManager;

// Base class given by hand (docs/Overrides.csv).
class SlSceneUnlitModelsTask : public SlSceneTask
{
public:
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void InitForDeferredShading(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    int Id() const;
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    SlSceneUnlitModelsTask();  // 0x0064D1B0
    // Id() const;  // 0x0064D240
    int Is(unsigned int);  // 0x0064D270
    // ~SlSceneUnlitModelsTask();  // 0x0064D2C0
    void Process(SlRenderContext&, SlSceneManager*);  // 0x0064D300
    void ReleaseRenderTargetsForResize();  // 0x0064D490 [file-fp]
    // SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064D560
    // InitForDeferredShading(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064D630
};
