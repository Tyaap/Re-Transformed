#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

class CMarkerObject : public CObjectEntry
{
public:
    virtual bool Render() override; // 0x005FE060
    virtual void AddToRenderQueue(bool) {} // 0x0068CB30
    virtual void AddToRenderQueueUnsorted(bool) {} // 0x0068CB30
    virtual const void * GetData() const { return m_pDefinition; } // 0x0049CD40
    virtual int GetLayer() const override; // 0x0049B480
    virtual void SetLayer(int) override; // 0x0049CD50
    virtual int GetObjectSize() override; // 0x0049CE00

    CMarkerObject(const Siff::Object::TableEntry*);  // 0x0049CD60 [vtable-ref]

    Siff::Object::MarkerObject * m_pDefinition; // +0x138
};
