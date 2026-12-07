#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlMaterialBinding;
class SlPrimitive;
class SlRenderContext;
class SlSceneManager;
class SlSceneSortList;

// Base class given by hand (docs/Overrides.csv).
class SlSceneGBufferTask : public SlSceneTask
{
public:
    void SetTargets(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    void Init(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    int Id() const;
    void ReleaseTargets();
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void ClearTargets(SlRenderContext&, const float*, unsigned int);  // 0x0063CBD0
    // ReleaseTargets();  // 0x0063CD50
    // SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0063CFC0  RETURNS AN OBJECT BY VALUE (hidden pointer); type not known
    void Process(SlRenderContext&, SlSceneManager*);  // 0x0063D2A0
    void ThreadProcess(SlRenderContext&, SlSceneSortList*, unsigned int);  // 0x0063D440 [const]
    SlSceneGBufferTask();  // 0x0063D6D0
    // Id() const;  // 0x0063D7B0
    int Is(unsigned int);  // 0x0063D7E0
    // ~SlSceneGBufferTask();  // 0x0063D830
    void OnRefCount0();  // 0x0063D9D0
    // ~SlSceneGBufferTask();  // 0x0063DC20
    // Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0063DC60

    SlResPtr<SlTexture > m_buffer0; // +0x108
    SlResPtr<SlTexture > m_buffer1; // +0x10C
    SlResPtr<SlTexture > m_buffer2; // +0x110
    SlResPtr<SlTexture > m_buffer3; // +0x114
    SlResPtr<SlPrimitive > m_quad; // +0x118
    SlResPtr<SlMaterial2 > m_clearMaterial; // +0x11C
    SlResPtr<SlMaterialBinding > m_binding; // +0x120
    SlSceneSortList * m_pSortList; // +0x124
    unsigned int m_128; // +0x128
};
