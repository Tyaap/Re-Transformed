#pragma once
#include "SlModelWorkInstance.h"
#include "SlSceneManager/PcDx9/SlScenePSSMTask_Platform.h"
#include "SlMaths/Common/SlCullSphere.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneViewState.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlPrimitive;
class SlRenderContext;
class SlSceneEntity;
class SlSceneManager;
class SlSceneSortList;
class SlVertexDeclaration;
struct SlModelWorkInstance;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SlScenePSSMTask : public SlSceneTask
{
public:
    int Id() const;
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void Invalidate();  // 0x00642F90
    void SetLightMatrix(const SlSimdMath::SlMatrix4&);  // 0x00642FC0
    void EstimateWorldSphere(SlRenderContext&, SlSceneManager*);  // 0x006430C0
    void Init(SlRenderContext&, unsigned int, unsigned int);  // 0x006431A0
    void UpdateSplits(SlRenderContext&, SlSceneManager*);  // 0x00643350
    SlScenePSSMTask();  // 0x00643B90
    // Id() const;  // 0x00643D70
    int Is(unsigned int);  // 0x00643DA0
    // ~SlScenePSSMTask();  // 0x00643DF0
    // ~SlScenePSSMTask();  // 0x00643EE0
    void RenderScene(SlRenderContext&, SlSceneManager*, unsigned int, float);  // 0x00643F20 [fp-callees]
    void ThreadProcess(SlRenderContext&, SlSceneSortList*, unsigned int);  // 0x006440C0
    void Process(SlRenderContext&, SlSceneManager*);  // 0x00644370 [scored]
    void RangeTestCallback(const SlSimdMath::SlVector4&, float, SlCullSphere*, SlSceneEntity*, SlSceneViewState);  // 0x00644760

    SlSimdMath::SlMatrix4 m_lightMatrix; // +0x110
    SlSimdMath::SlMatrix4 m_lightSource; // +0x150
    SlSimdMath::SlMatrix4 m_splitViews[4]; // +0x190
    SlSimdMath::SlMatrix4 m_splitProjections[4]; // +0x290
    SlSimdMath::SlVector4 m_viewSpheres[4]; // +0x390
    SlSimdMath::SlVector4 m_worldSpheres[4]; // +0x3D0
    SlResPtr<SlTexture> m_shadowTexture; // +0x410
    SlResPtr<SlPrimitive> m_primitive; // +0x414
    unsigned int m_cascadeCount; // +0x418
    unsigned int m_maxCascades; // +0x41C
    unsigned int m_size; // +0x420
    float m_splitDistance[4]; // +0x424
    float m_minModelSize[4]; // +0x434
    unsigned int m_useWorldSphere[4]; // +0x444
    int m_splitDirty[4]; // +0x454
    float m_lambda; // +0x464
    float m_farthest; // +0x468
    float m_extent; // +0x46C
    SlResPtr<SlVertexDeclaration> m_vertexDeclaration; // +0x470
    SlScenePSSMTask_Platform m_platform; // +0x474
    int m_autoSplitDistances; // +0x480
    SlModelWorkInstance m_instances[512]; // +0x490
    unsigned int m_lightLayerMask; // +0x22490
    SlCullSphere m_worldSphere; // +0x224A0
};

extern unsigned int g_GameModeHash;                            // 0x00BCC530
