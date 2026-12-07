#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ServiceBase.h"
class SeWindowNode;
class SlRenderContext;
class ViewportOverlayNodeRenderTaskData;

class ViewportOverlayNodeRenderable
{
public:
    virtual void RenderTask(SlRenderContext&, SeWindowNode*, ViewportOverlayNodeRenderTaskData*) {} // 0x004EFBF0
    virtual void UpdateRenderData(ViewportOverlayNodeRenderTaskData*) {} // 0x0068CB30
    virtual ~ViewportOverlayNodeRenderable() {} // 0x008B6550

    ViewportOverlayNodeRenderable() : m_viewport(-1) {}

    int m_viewport; // +0x4
};

class Inventory;
class Racer;
namespace SlSimdMath { class SlVector4; }

// base ViewportOverlayNodeRenderable at +0x14
class TargetingAir : public ServiceBase, public ViewportOverlayNodeRenderable
{
public:
    virtual ~TargetingAir(); // 0x008B6D30
    virtual void InitialiseService(); // 0x008B6590
    virtual void SetServiceObject(void*); // 0x005028B0
    virtual void UpdateService(float); // 0x008B6840

    bool ProjectToWindow(SeWindowNode *window, const SlSimdMath::SlVector4 &point, float *x, float *y);  // 0x008B6620
    void UpdateRenderData(ViewportOverlayNodeRenderTaskData *data);  // 0x008B6930 (the override; this is the renderable base at +0x14)

    TargetingAir();  // 0x008B65C0 [file-fp]
    // ProjectToWindow(SeWindowNode*, const SlSimdMath::SlVector4&, float*, float*);  // 0x008B6620

    Racer * m_pRacer; // +0x1C
    Racer * m_pTargetRacer; // +0x20
    Inventory * m_pInventory; // +0x24
    unsigned int m_reticleAllowed; // +0x28
    unsigned int m_airWeaponSelected; // +0x2C
    unsigned int m_initialised; // +0x30
    SlSimdMath::SlVector4 m_reticlePosition; // +0x40
};
