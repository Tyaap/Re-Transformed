#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/HUDObject_PlaceholderText.h"
#include "ObjectEntry.h"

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

	bool ChangeString(unsigned int id);  // 0x00496EB0
	bool ChangeString(unsigned int id, const SiffLoadSet* loadSet);  // 0x00496F30
	int GetStringPixelWidth(unsigned int maxLength);  // 0x00497040
	void SetStringGenerator(CStringGenerator* generator)
	{
		CStringGenerator* previous = m_pGenerator;
		if (m_ownsGenerator != 0 && previous != generator)
		{
			m_ownsGenerator = 0;
			--previous->m_refCount;
			delete m_pGenerator;
			previous = 0;
		}
		m_pGenerator = generator;
		if (generator != 0)
		{
			++generator->m_refCount;
		}
		if (previous != 0)
		{
			--previous->m_refCount;
		}
	}

	CTextObject(const Siff::Object::TableEntry* entry);  // 0x00496910
	void CopyStringGenerator(CStringGenerator* source);  // 0x00496C90
	int GetStringPixelWidth();  // 0x00496FA0

	Siff::Object::TextObject* m_pRecord; // +0x138
	CStringGenerator* m_pGenerator; // +0x13C
	unsigned char m_ownsGenerator; // +0x140
};
