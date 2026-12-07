#pragma once
#include "SlResPtr.h"
#include "SlSSAOSettings.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;
class SlVertexDeclaration;

// Base class given by hand (docs/Overrides.csv).
class SlSceneSSAOTask : public SlSceneTask
{
public:
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void CreateWorkTargets(SlRenderContext &, const SlResPtr<SlTexture> &);
    static void AssignBoth(SlResPtr<SlTexture> &, SlResPtr<SlTexture> &);
    struct FloatRect { float m_u0; float m_v0; float m_u1; float m_v1; };
    void DrawFullScreenQuadOff(SlRenderContext &, const SlResPtr<SlTexture> &, const FloatRect *);
    void DrawFullScreenQuad(SlRenderContext &, const SlResPtr<SlTexture> &, const FloatRect *);
    void Composite(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, unsigned int);
    void RenderOcclusion(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void RenderLinearDepth(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void Blur(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void Init(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    int Id() const;
    static int s_bMultiViewportLowQualityEnabled;  // 0x00BC6A78
    void SetupViewport(const SlResPtr<SlTexture> &, SlViewport &);  // in line at every PC site, no copy
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void GetSampleOffsetsBox3x3(unsigned int, unsigned int, float*);  // 0x0063E380
    SlSceneSSAOTask();  // 0x0063E460
    // Id() const;  // 0x0063E560
    int Is(unsigned int);  // 0x0063E590
    // ~SlSceneSSAOTask();  // 0x0063E600
    void ReleaseRenderTargetsForResize();  // 0x0063E970
    // CreateWorkTargets(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x0063EBE0
    // AssignBoth(SlResPtr<SlTexture>&, SlResPtr<SlTexture>&) static;  // 0x0063EE40
    // ~SlSceneSSAOTask();  // 0x0063EED0
    // SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0063EF10 [file-fp]
    // DrawFullScreenQuadOff(SlRenderContext&, const SlResPtr<SlTexture>&, const SlSceneSSAOTask::FloatRect*);  // 0x0063F0A0
    // DrawFullScreenQuad(SlRenderContext&, const SlResPtr<SlTexture>&, const SlSceneSSAOTask::FloatRect*);  // 0x0063F370
    // Composite(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, unsigned int);  // 0x0063F640
    // RenderOcclusion(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0063FF40
    // RenderLinearDepth(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00640A00
    // Blur(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00641090
    void Finalise(SlRenderContext&, unsigned int);  // 0x006413D0
    void Process(SlRenderContext&, SlSceneManager*);  // 0x00641400
    // Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x006415B0

    SlSSAOSettings m_settings; // +0x108
    int m_enabled; // +0x148
    int m_blurEnabled; // +0x14C
    int m_showOnly; // +0x150
    int m_postBlurGaussEnabled; // +0x154
    int m_available[3]; // +0x158
    SlResPtr<SlTexture> m_occlusion; // +0x164
    SlResPtr<SlTexture> m_unknown168; // +0x168
    SlResPtr<SlTexture> m_occlusionSpare; // +0x16C
    SlResPtr<SlTexture> m_unknown170; // +0x170
    SlResPtr<SlTexture> m_linearDepth; // +0x174
    SlResPtr<SlTexture> m_unknown178; // +0x178
    SlResPtr<SlTexture> m_noise; // +0x17C
    SlResPtr<SlTexture> m_source; // +0x180
    SlResPtr<SlTexture> m_output; // +0x184
    SlResPtr<SlTexture> m_depth; // +0x188
    SlResPtr<SlTexture> m_normals; // +0x18C
    SlResPtr<SlTexture> m_result; // +0x190
    SlResPtr<SlTexture> m_extra; // +0x194
    SlResPtr<SlMaterial2> m_downscaleMaterial; // +0x198
    SlResPtr<SlMaterial2> m_postMaterial; // +0x19C
    SlResPtr<SlMaterial2> m_material; // +0x1A0
    SlResPtr<SlVertexDeclaration> m_declaration; // +0x1A4
};
