#pragma once
// The DynamicGameLoader constructor, inlined into every derived constructor (DynamicSoundBank
// 0x008BFA30, ...): a new loader joins the game data loader's pending list (0x00BD6E10), which
// tells it to gather its resources once the level's own resources are in. The destructor
// (0x006EFC90, GameAudioManager.cpp) takes it out again.
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"

void GameDataLoader_AddPending(DynamicGameLoader* loader);                // 0x0072D380

inline DynamicGameLoader::DynamicGameLoader()
{
	GameDataLoader_AddPending(this);
}
