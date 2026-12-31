#pragma once
// The DynamicGameLoader constructor: a new loader joins the game data loader's pending list, which tells it to gather
// its resources once the level's own resources are in. The destructor (GameAudioManager.cpp) takes it out again.
#include "GameAudioManager.h"

void GameDataLoader_AddDynamicLoaderObj(DynamicGameLoader* loader);  // 0x0072D380

inline DynamicGameLoader::DynamicGameLoader()
{
	GameDataLoader_AddDynamicLoaderObj(this);
}
