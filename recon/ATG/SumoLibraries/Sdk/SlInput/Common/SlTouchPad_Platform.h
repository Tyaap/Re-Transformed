#pragma once
#include "SlTouchPadTypes.h"
#include "SlTouchPad.h"

class SlTouchPad_Platform : public SlTouchPad
{
public:
    virtual void FillInXFormConfig(float*) const override; // 0x00612870
    virtual const SlTouch* GetTouch(unsigned int, int) const override; // 0x006128E0
    virtual void ClearAllTouches(int) override; // 0x00612930
    virtual void ClearTouch(short, int) override; // 0x00612B30
    virtual void UpdateTouchDatabase() override; // 0x00612DD0

    int FindFreeTouch() const;  // 0x006128B0
    SlTouchPad_Platform();  // 0x00612C00
    static void SetScreenSize(unsigned int, unsigned int);  // 0x00612CC0
    static void QueueTouchInput(unsigned int, void*);  // 0x00613720

    char m_unknownDC[0x4];
    unsigned int m_isFirstUpdate; // +0xE0  Guessed: the name.
    unsigned short m_recordIds[10]; // +0xE4
    int m_windowsIds[10]; // +0xF8
    unsigned char m_mapped; // +0x120
    SlTouchRecord m_records[10]; // +0x124
    SlTouchRecord m_lastRecords[10]; // +0x354
};
