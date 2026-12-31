#pragma once
#include "GenHashTable_AnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateTransform : public AnimationStateSelector
{
public:
	virtual bool SelectNewAnimByPriority() override; // 0x008A08A0
	virtual int SelectAnimToPlay() override; // 0x008A07F0

	AnimationStateTransform(GenHashTable_AnimationHashes stateHash, char* name);  // 0x008A07C0
};
