#pragma once
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlRenderContext;
class SlSceneManager;

// Base class given by hand (docs/Overrides.csv).
class SlSceneForwardRenderTask : public SlSceneTask
{
public:
    int Id() const;
    void Init(SlRenderContext &, const SlResPtr<SlTexture> &, const SlResPtr<SlTexture> &);
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    SlSceneForwardRenderTask();  // 0x00637250
    // Id() const;  // 0x006372F0
    int Is(unsigned int);  // 0x00637320
    void Process(SlRenderContext&, SlSceneManager*);  // 0x00637370
    // ~SlSceneForwardRenderTask();  // 0x006378B0
    // Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00637960

    char m_unknown108[0xC];
    unsigned int m_lightMask; // +0x114
    char m_unknown118[0x40];
    SlResPtr<SlTexture> m_sampler6Texture; // +0x158
};
