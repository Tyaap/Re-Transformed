#pragma once
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlResPtr.h"
#include "SlSceneSSAOTask.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlRenderContext;
class SlSceneManager;

// Base class given by hand (docs/Overrides.csv).
class SlSceneSSAOFogTask : public SlSceneTask
{
public:
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);  // 0x0064D0D0
    int Id() const;
    void Init(SlRenderContext &, SlSceneRef<SlSceneSSAOTask>, SlSceneRef<SlSceneTask>, SlSceneRef<SlSceneTask>, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void Process(SlRenderContext&, SlSceneManager*);  // 0x0064C860
    SlSceneSSAOFogTask();  // 0x0064C920
    // Id() const;  // 0x0064C9D0
    int Is(unsigned int);  // 0x0064CA00
    // ~SlSceneSSAOFogTask();  // 0x0064CA70
    // Init(SlRenderContext&, SlSceneRef<SlSceneSSAOTask>, SlSceneRef<SlSceneTask>, SlSceneRef<SlSceneTask>, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064CBD0
    void OnDelete();  // 0x0064CE40
    void ReleaseRenderTargetsForResize();  // 0x0064CFF0
    // SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064D0D0
    // ~SlSceneSSAOFogTask();  // 0x0064D170

    SlSceneRef<SlSceneTask> m_withFogTask; // +0x108
    SlSceneRef<SlSceneSSAOTask> m_ssaoTask; // +0x10C
    SlSceneRef<SlSceneTask> m_noFogTask; // +0x110
    SlResPtr<SlTexture> m_colour; // +0x114
    SlResPtr<SlTexture> m_depth; // +0x118
};
