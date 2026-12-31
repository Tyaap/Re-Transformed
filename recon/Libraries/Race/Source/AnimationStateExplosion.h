#pragma once
#include "GenHashTable_AnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateExplosion : public AnimationStateSelector
{
public:
	virtual int SelectAnimToPlay() override; // 0x0089ED00

	AnimationStateExplosion(GenHashTable_AnimationHashes stateHash, char* name);  // 0x0089ECD0
};
