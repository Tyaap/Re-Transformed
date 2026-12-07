#pragma once
#include "ATG/SumoEngine/Sdk/SeAudio_Wwise/Common/MusicObjectCallBack.h"

class GameAudioManager;

class GameMusicCB : public MusicObjectCallBack
{
public:
    virtual void OnNotification(int, float, float, float, float) override; // 0x0080C9A0

    GameMusicCB(GameAudioManager *owner) : m_pOwner(owner), m_lastNotification(0) {}   // inlined into GameAudioManager::GameAudioManager (0x006F3840)

    void Reset();  // 0x0080C9E0

    GameAudioManager * m_pOwner; // +0x4
    int m_lastNotification; // +0x8
};
