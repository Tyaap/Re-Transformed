#pragma once
#include "Libraries/Race/Source/DialogueArgs.h"

class Announcer
{
public:
    static void PlayDynamicAudioEvent(DialogueArgs, DialogueArgs, unsigned int, unsigned int);  // 0x007481E0
    static unsigned int PlayAnnouncerShout(unsigned int, unsigned int, unsigned int, unsigned int);  // 0x00748290
};
