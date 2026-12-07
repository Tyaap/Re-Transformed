#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateOvertake : public ::AnimationStateSelector
{
public:
    virtual int SelectAnimToPlay() override; // 0x0089F9E0

    AnimationStateOvertake(GenHashTable_AnimationHashes, char*);  // 0x0089F9B0 [vtable-ref]

    char m_unknown6C[0x4]; // up to the class size 0x70 (Animator allocates 0x70 at 0x007B155A; Wii U __ct__ li r3, 0x70)
};
