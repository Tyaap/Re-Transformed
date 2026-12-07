#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/HUDObject_PlaceholderText.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

void CText_Utf8ToWide(unsigned short* dest, const char* text);  // 0x0049A0F0

class CTextObject : public CObjectEntry
{
public:
    virtual ~CTextObject(); // 0x00496AA0
    virtual void KillObject() override; // 0x00496C30
    virtual bool Render() override; // 0x00496DD0
    virtual const void * GetData() const { return m_pRecord; } // 0x0049CD40
    virtual int GetLayer() const override; // 0x004967B0
    virtual void SetLayer(int) override; // 0x004967C0
    virtual int GetObjectSize() override; // 0x00496EA0
    virtual void FixupPointers() override; // 0x00496AD0
    virtual void UpdateRenderProperties() override; // 0x004970F0

    bool ChangeString(unsigned int);  // 0x00496EB0
    bool ChangeString(unsigned int, const SiffLoadSet *);  // 0x00496F30
    int GetStringPixelWidth(unsigned int maxLength);  // 0x00497040
    void SetStringGenerator(CStringGenerator* generator) { CStringGenerator* previous = m_pGenerator; if (m_ownsGenerator != 0 && previous != generator) { m_ownsGenerator = 0; --previous->m_refCount; delete m_pGenerator; previous = 0; } m_pGenerator = generator; if (generator != 0) { ++generator->m_refCount; } if (previous != 0) { --previous->m_refCount; } }  // no PC copy (in line in KillObject, the destructor, ChangeString, SceneManager::ChangeTextObjectString)

    CTextObject(const Siff::Object::TableEntry*);  // 0x00496910
    // ~CTextObject();  // 0x00496B70
    void CopyStringGenerator(CStringGenerator*);  // 0x00496C90
    // ChangeString(unsigned int);  // 0x00496EB0
    // ChangeString(unsigned int, const SiffLoadSet*);  // 0x00496F30 [file-fp]
    int GetStringPixelWidth();  // 0x00496FA0
    // GetStringPixelWidth(unsigned int);  // 0x00497040

    Siff::Object::TextObject * m_pRecord; // +0x138
    CStringGenerator * m_pGenerator; // +0x13C
    unsigned char m_ownsGenerator; // +0x140
};
