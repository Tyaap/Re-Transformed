#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/PLAYBACKTYPE.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

namespace Siff { namespace KeyFrame { class GouraudKeyFrameData; }}

class CGouraudObject : public CObjectEntry
{
public:
    virtual bool PlayAnimByHash(unsigned int, unsigned int, unsigned int, PLAYBACKTYPE, int, bool) override; // 0x0049A680
    virtual bool MoveToKeyFrame(unsigned int, PLAYBACKTYPE, bool) override; // 0x0049A550
    virtual bool SetObjectKeyframeByHash(unsigned int, unsigned int, float, bool) override; // 0x0049A1B0
    virtual bool Render() override; // 0x0049A490
    virtual bool GetKeyframeDataAtKeyframe(Siff::KeyFrame::KeyFrameData&, unsigned int) override; // 0x0049CB30
    virtual const void * GetData() const override; // 0x0049A180
    virtual int GetLayer() const override; // 0x0049A190
    virtual void SetLayer(int) override; // 0x0049A1A0
    virtual int GetObjectSize() override; // 0x0049A540
    virtual void FixupPointers() override; // 0x0049A3F0
    virtual bool GetCornerVerts(float*) const override; // 0x0049AAB0
    virtual bool IsPointInsideObject(float, float) const override; // 0x0049AC30
    virtual void UpdateRenderProperties() override; // 0x0049A830
    virtual void GetKeyframeProperties() override; // 0x0049A7E0

    CGouraudObject(const Siff::Object::TableEntry*);  // 0x0049A2B0 [vtable-ref]

    Siff::KeyFrame::GouraudKeyFrameData m_gouraudState; // +0x138
    Siff::Object::GouraudObject * m_pRecord; // +0x170
};
