#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlMaterialBinding;
class SlPrimitive;
class SlRenderContext;
class SlSceneManager;

// Base class given by hand (docs/Overrides.csv).
class SlScenePassThroughTask : public SlSceneTask
{
public:
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void Init(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    int Id() const;
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void SetAlphaBlend(unsigned int);  // 0x006424E0
    void Process(SlRenderContext&, SlSceneManager*);  // 0x006424F0
    void OnRefCount0();  // 0x006426F0 [file-fp]
    void ReleaseRenderTargetsForResize();  // 0x00642850
    // SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00642920
    SlScenePassThroughTask();  // 0x006429C0
    // Id() const;  // 0x00642A70
    int Is(unsigned int);  // 0x00642AA0
    ~SlScenePassThroughTask();  // 0x00642B10
    // ~SlScenePassThroughTask();  // 0x00642C80
    // Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00642CC0

    unsigned int m_blend; // +0x108
    SlResPtr<SlPrimitive> m_quad; // +0x10C
    SlResPtr<SlTexture> m_source; // +0x110
    SlResPtr<SlMaterial2> m_material; // +0x114
    SlResPtr<SlMaterialBinding> m_binding; // +0x118
};
