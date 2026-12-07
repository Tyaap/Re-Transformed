#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;

// Base class given by hand (docs/Overrides.csv).
class SlSceneFogTask : public SlSceneTask
{
public:
    void Init(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    int Id() const;
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    SlSceneFogTask();  // 0x0064B6F0
    // Id() const;  // 0x0064B790
    int Is(unsigned int);  // 0x0064B7C0
    // ~SlSceneFogTask();  // 0x0064B830
    void OnRefCount0();  // 0x0064B940
    // ~SlSceneFogTask();  // 0x0064BA50
    // Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064BA90
    void ReleaseRenderTargetsForResize();  // 0x0064BD20
    // SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064BE80
    void Process(SlRenderContext&, SlSceneManager*);  // 0x0064BFF0

    SlResPtr<SlTexture> m_gBuffer; // +0x108
    SlResPtr<SlTexture> m_depth; // +0x10C
    SlResPtr<SlTexture> m_colour; // +0x110
    SlResPtr<SlMaterial2> m_material; // +0x114
};
