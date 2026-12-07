#pragma once
#include "list"

class iSQueueEntryPriTTL;

class iSQueuePriTTL
{
public:
    virtual ~iSQueuePriTTL(); // 0x00810B10

    iSQueuePriTTL();
    void Update(unsigned int);
    int AddEntry(::iSQueueEntryPriTTL *);

    // ~iSQueuePriTTL();  // 0x00810830
    int ClearAllEntries();  // 0x00810AA0

    ::std::list< ::iSQueueEntryPriTTL *> m_entries; // +0x4
    char m_unknown10; // +0x10
    char m_drawDebug; // +0x11
    char m_killMatches; // +0x12
    ::iSQueueEntryPriTTL * m_pCurrent; // +0x14
};

class iSQueueEntryPriTTL
{
public:
    virtual ~iSQueueEntryPriTTL() {} // 0x00810E10
    virtual void Trigger(); // 0x00810700
    virtual int Update(unsigned int); // 0x00810710
    virtual void DrawDebug(int&, int&) = 0;
    virtual bool IsMatch(::iSQueueEntryPriTTL*) { return false; } // 0x00494960
    virtual void MarkAsDead(); // 0x00810750

    unsigned int m_wait; // +0x4
    unsigned int m_age; // +0x8
    unsigned int m_playTime; // +0xC
    unsigned int m_delay; // +0x10
    unsigned char m_priority; // +0x14
    char m_triggered; // +0x15
    char m_dead; // +0x16
    char m_dropDuplicate; // +0x17
};
