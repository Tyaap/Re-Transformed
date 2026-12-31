#pragma once
#include "GenHashTable_AnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateSelectReactionFromPool : public AnimationStateSelector
{
public:
	virtual int SelectAnimToPlay() override; // 0x0089F880

	AnimationStateSelectReactionFromPool(GenHashTable_AnimationHashes stateHash, char* name);  // 0x0089F840

	int m_lastAnimHash; // +0x6C
};
