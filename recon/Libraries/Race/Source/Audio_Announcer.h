#pragma once
#include "DialogueArgs.h"

class Announcer
{
public:
	static void PlayDynamicAudioEvent(DialogueArgs event, DialogueArgs argument, unsigned int queued, unsigned int priority);  // 0x007481E0
	static unsigned int PlayAnnouncerShout(unsigned int shout, unsigned int queued, unsigned int wait, unsigned int priority);  // 0x00748290
};
