#pragma once
#include "GenHashTable_AnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateAllStar : public AnimationStateSelector
{
public:
	virtual float GetQueueTime() override; // 0x0089E330
	virtual int SelectAnimToPlay() override; // 0x0089E2F0

	AnimationStateAllStar(GenHashTable_AnimationHashes stateHash, char* name);  // 0x0089E2C0
};

class AnimationStateAllStarAttack : public AnimationStateSelector
{
public:
	virtual float GetQueueTime() override; // 0x0089E330
	virtual int SelectAnimToPlay() override; // 0x0089E300

	AnimationStateAllStarAttack(GenHashTable_AnimationHashes hash, char* name);
};
