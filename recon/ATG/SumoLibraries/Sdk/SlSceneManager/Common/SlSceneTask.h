#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlSceneCamera.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneViewState.h"
#include "SlSceneRtti.h"
#include "SlSceneSphereTreeCallback.h"

class SlCullSphere;
class SlRenderContext;
class SlSceneEntity;
class SlSceneManager;
class SlSceneSortList;

// base SlSceneSphereTreeCallback
// No vtable of its own; the number of its virtual functions is unknown.
class SlSceneTask : public SlSceneRtti, public SlSceneSphereTreeCallback
{
public:
    virtual void VisibilityCallback(SlRenderContext&, const SlSimdMath::SlMatrix4&, SlCullSphere*, SlSceneEntity*, SlSceneViewState);
    int Is(unsigned int);  // 0x004616F0
    int Id() const;
    virtual void Process(SlRenderContext &, SlSceneManager *);
    virtual void Process2(SlRenderContext &, SlSceneManager *) {}
    virtual void ThreadProcess(SlRenderContext &, SlSceneSortList *, unsigned int) {}
    SlSceneRef<SlSceneCamera> GetSceneCamera() const;
    void SetSceneCamera(const SlSceneRef<SlSceneCamera>&);
    void SetColourTexture(unsigned int, const SlResPtr<SlTexture> &);
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    // GetSceneCamera() const;  // 0x00461630
    // SetSceneCamera(const SlSceneRef<SlSceneCamera>&);  // 0x00461650
    // Is(unsigned int);  // 0x004616F0
    // SetColourTexture(unsigned int, const SlResPtr<SlTexture>&);  // 0x004DC360
    // Process(SlRenderContext&, SlSceneManager*);  // 0x00636090
    ~SlSceneTask();  // 0x006361F0
    // Id() const;  // 0x006362F0
    SlSceneTask();  // 0x00636320

    SlRenderTarget m_renderTarget; // +0xC
    SlViewport m_viewport; // +0x6C
    SlRenderTargetClear m_clear; // +0x84
    SlRenderState m_renderState; // +0xA0
    SlSceneRef<SlSceneCamera> m_sceneCamera; // +0xD0
    unsigned int m_renderMode; // +0xD4
    unsigned int m_modelMask; // +0xD8
    unsigned int m_gatherFlags; // +0xDC
    SlSceneManager * m_pSceneManager; // +0xE0
    int m_enabled; // +0xE4
    SlStringT<char> m_name; // +0xE8
};
