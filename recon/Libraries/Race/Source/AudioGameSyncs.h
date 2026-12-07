#pragma once
#include "AudioStates.h"
#include "AudioSwitches.h"
#include "AudioRTCPs.h"

class AudioGameSyncs
{
public:
    static unsigned int GetGameSync(int);  // 0x00704270
    static unsigned int GetGameState(int);  // 0x00704290 [callgraph3]
    static unsigned int GetDialogueArg(int);  // 0x007042B0
    static unsigned int GetRTCP(int);  // 0x007042D0
};
