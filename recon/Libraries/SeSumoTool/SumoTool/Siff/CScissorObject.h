#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

class CScissorObject : public CObjectEntry
{
public:
    virtual bool Render() override; // 0x0049C5A0
    virtual const void * GetData() const override; // 0x0049C2C0
    virtual int GetLayer() const { return 0; } // 0x0045FC10
    virtual void SetLayer(int) {} // 0x0068CB30
    virtual int GetObjectSize() override; // 0x0049C3A0
    virtual void UpdateRenderProperties() override; // 0x0049C3B0

    CScissorObject(const Siff::Object::TableEntry*);  // 0x0049C2D0 [vtable-ref]

    float m_clipTop; // +0x138
    float m_clipLeft; // +0x13C
    float m_clipBottom; // +0x140
    float m_clipRight; // +0x144
    char m_clipValid; // +0x148
    Siff::Object::ScissorObject * m_pDefinition; // +0x14C
};
