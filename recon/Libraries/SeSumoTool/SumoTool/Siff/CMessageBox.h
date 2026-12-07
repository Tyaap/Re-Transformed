#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

class CMessageBox : public CObjectEntry
{
public:
    virtual bool Render() override; // 0x0049CF70
    virtual const void * GetData() const { return m_pData; } // 0x0049CD40
    virtual int GetLayer() const override; // 0x0049CE20
    virtual void SetLayer(int) override; // 0x0049CE10
    virtual int GetObjectSize() override; // 0x0049CE00
    virtual void FixupPointers() override; // 0x0049CED0

    CMessageBox(const Siff::Object::TableEntry*);  // 0x0049CE30 [vtable-ref]

    Siff::Object::MessageBoxObject * m_pData; // +0x138
};
