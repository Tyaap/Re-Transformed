#pragma once
#include "AudioStates.h"
#include "AudioSwitches.h"
#include "AudioRTCPs.h"

class AudioGameSyncs
{
public:
	static unsigned int GetGameSync(int gameSync);  // 0x00704270
	static unsigned int GetGameState(int gameState);  // 0x00704290
	static unsigned int GetDialogueArg(int dialogueArg);  // 0x007042B0
	static unsigned int GetRTCP(int rtcp);  // 0x007042D0
};
