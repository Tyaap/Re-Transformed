#pragma once
#include "SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlMaterialBinding;
class SlRenderContext;
class SlSceneManager;
class SlVertexDeclaration;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SlSceneDOFTask : public SlSceneTask
{
public:
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void DrawFullScreenQuad(SlRenderContext &, const SlResPtr<SlTexture> &);
    void DoDownsample(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void DoGaussianBlur(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void DoDofNearCoc(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void DoSmallBlur(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void DoCopy(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void Init(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    int Id() const;
    int Is(unsigned int);
    static bool ms_bEnabled;  // 0x00BC6A00
    static bool ms_bFullResolution;  // 0x00BC6A01
    static bool ms_bTrackPosition;  // 0x00BC6A02
    static float ms_dofLerpBias[4];  // 0x00BC69E0
    static float ms_dofLerpScale[4];  // 0x00BC69F0
    static float ms_farDistances[2];  // 0x00BC69C8
    static float ms_farStrength;  // 0x00BC69C0
    static float ms_nearDistances[2];  // 0x00BC69D0
    static float ms_nearStrength;  // 0x00BC69C4
    static SlSimdMath::SlVector4 ms_positionToTrack;  // 0x00BC6A10
    float GaussianDistribution(float x, float y, float rho);
    void SetupViewport(const SlResPtr<SlTexture> &, SlViewport &);  // in line at every PC site, no copy
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void GetSampleOffsetsGaussBlur5x5(unsigned int, unsigned int, float*, float*, float);  // 0x0062B170
    static void SetDOFParams(bool, float, float, float, float, float, float, float, float, float, bool, bool, const SlSimdMath::SlVector4&);  // 0x0062B3F0
    void SetShaderConstants(SlRenderContext&);  // 0x0062B4D0
    // SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062B790
    // DrawFullScreenQuad(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x0062BBA0 [callgraph3]
    // DoDownsample(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062BE30
    // DoGaussianBlur(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062C190
    // DoDofNearCoc(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062C490
    // DoSmallBlur(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062C7C0
    void DoApplyDepthOfField(SlRenderContext&);  // 0x0062CAC0
    // DoCopy(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062CE70
    void Process(SlRenderContext&, SlSceneManager*);  // 0x0062D190 [file-fp]
    SlSceneDOFTask();  // 0x0062D240
    // Id() const;  // 0x0062D300
    // Is(unsigned int);  // 0x0062D330
    // ~SlSceneDOFTask();  // 0x0062D3A0
    void OnRefCount0();  // 0x0062D5A0
    // ~SlSceneDOFTask();  // 0x0062D850
    // Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0062D890

    SlResPtr<SlTexture > m_source; // +0x108
    SlResPtr<SlTexture > m_depth; // +0x10C
    SlResPtr<SlMaterial2 > m_material; // +0x110
    SlResPtr<SlMaterialBinding > m_binding; // +0x114
    SlResPtr<SlVertexDeclaration > m_vertexDeclaration; // +0x118
    SlResPtr<SlTexture > m_downsampled; // +0x11C
    SlResPtr<SlTexture > m_blurred; // +0x120
    SlResPtr<SlTexture > m_nearCoc; // +0x124
    SlResPtr<SlTexture > m_output; // +0x128
};
