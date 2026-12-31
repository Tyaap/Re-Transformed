#pragma once
#include "GenHashTable_AnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateOvertake : public AnimationStateSelector
{
public:
	virtual int SelectAnimToPlay() override; // 0x0089F9E0

	AnimationStateOvertake(GenHashTable_AnimationHashes stateHash, char* name);  // 0x0089F9B0

	char m_unknown6C[0x4]; // padding up to the class size 0x70
};
