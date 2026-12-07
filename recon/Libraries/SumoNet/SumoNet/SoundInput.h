#pragma once
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"  // names Wwise SDK types
class SoundInputBase
{
public:
    virtual bool InputOn(unsigned int, unsigned int, unsigned int) = 0;
    virtual bool InputOff() = 0;
    virtual void Execute(void*) = 0;
    virtual void GetFormatCallback(AkAudioFormat&) = 0;
    virtual ~SoundInputBase() {} // 0x0048B150
};

class SoundInput : public SoundInputBase
{
public:
    virtual bool InputOn(unsigned int, unsigned int, unsigned int) override; // 0x00488D70
    virtual bool InputOff() override; // 0x00488E50
    virtual void Execute(void*) override; // 0x00488F80
    virtual void GetFormatCallback(AkAudioFormat&) override; // 0x00488F00
    virtual ~SoundInput(); // 0x00488C80

    SoundInput();

    // SoundInput();  // 0x00488BF0
    // ~SoundInput();  // 0x00488D10

    int m_playingId; // +0x4
    unsigned char * m_pRing; // +0x8
    unsigned int m_writePos; // +0xC
    unsigned int m_writeLaps; // +0x10
    unsigned int m_readPos; // +0x14
    int m_readLaps; // +0x18
    char m_unknown1C[0x4];
    // Guessed: the voice id the stream belongs to (SumoNetVoiceManager compares m_low / m_high / m_index)
    unsigned int m_idLow; // +0x20
    unsigned int m_idHigh; // +0x24
    unsigned int m_idIndex; // +0x28
    unsigned int m_unknown2C; // +0x2C
};

void SumoNetVoice_RingWrite(SoundInput* stream, const void* data, unsigned int size);  // 0x00488F20
