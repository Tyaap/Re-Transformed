#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

class CPointerAreaObject : public CObjectEntry
{
public:
    virtual bool Render() override; // 0x005FE060
    virtual void AddToRenderQueue(bool) {} // 0x0068CB30
    virtual void AddToRenderQueueUnsorted(bool) {} // 0x0068CB30
    virtual const void * GetData() const { return m_pData; } // 0x0049CD40
    virtual int GetLayer() const override; // 0x0049AEB0
    virtual void SetLayer(int) override; // 0x0049AEC0
    virtual int GetObjectSize() override; // 0x0049CE00
    virtual bool GetCornerVerts(float*) const override; // 0x0049B0E0
    virtual bool IsPointInsideObject(float, float) const override; // 0x0049B260
    virtual void UpdateRenderProperties() override; // 0x0049AFB0

    CPointerAreaObject(const Siff::Object::TableEntry*);  // 0x0049AED0 [vtable-ref]

    Siff::Object::PointerAreaObject * m_pData; // +0x138
};
