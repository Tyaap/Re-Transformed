#pragma once
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/iSAudience/iSQueuePriTTL.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

// base SlAudio_WwiseCallBackObject at +0x18
class AudioQueueEntry : public ::iSQueueEntryPriTTL, public SlAudio_WwiseCallBackObject
{
public:
    virtual ~AudioQueueEntry(); // 0x00811270
    virtual void Trigger() override; // 0x00810EF0
    virtual int Update(unsigned int) override; // 0x00810BD0
    virtual void DrawDebug(int&, int&) override; // 0x00810F70
    virtual bool IsMatch(::iSQueueEntryPriTTL*) override; // 0x00811330
    virtual void MarkAsDead() override; // 0x00810C00

    AudioQueueEntry(SlStringT<char>, unsigned int);
    SlStringT<char> GetEventName() const;
    virtual void OnCallBack(unsigned int, int, unsigned int *, float *);

    // ~AudioQueueEntry();  // 0x00810E50

    SlStringT<char> m_name; // +0x1C
    unsigned int m_gameObject; // +0x3C
    char m_playing; // +0x40
    unsigned int m_playingId; // +0x44
};

class AudioQueueEntryDialogue : public AudioQueueEntry
{
public:
    virtual ~AudioQueueEntryDialogue(); // 0x00811450
    virtual void Trigger() override; // 0x00810C20
    virtual bool IsMatch(::iSQueueEntryPriTTL*) override; // 0x00810CB0
    virtual void MarkAsDead() override; // 0x00810CE0

    AudioQueueEntryDialogue(unsigned int, unsigned int, unsigned int, const char *);

    // ~AudioQueueEntryDialogue();  // 0x00811080

    unsigned int m_event; // +0x48
    unsigned int m_argument; // +0x4C
    unsigned int m_sequence; // +0x50
    const char * m_pText; // +0x54
};

class AudioCharacerVoiceEvent : public AudioQueueEntryDialogue
{
public:
    virtual ~AudioCharacerVoiceEvent(); // 0x00811520
    virtual void Trigger() override; // 0x00810D20

    AudioCharacerVoiceEvent(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, int, int);

    // AudioCharacerVoiceEvent;  // 0x00811490

    unsigned int m_unknown58; // +0x58
    unsigned int m_unknown5C; // +0x5C
    int m_kind; // +0x60
    int m_variant; // +0x64
};
