#pragma once
// One sticker RewardProcessing::FindInterestingStuff found worth showing (StickerFunctions.cpp): RewardProcessing keeps
// up to five of them, their count.

struct RewardInteresting
{
	unsigned int sticker; // +0x0 the sticker's index
	unsigned int racer; // +0x4 the racer index that earned it
	unsigned int value; // +0x8 the value it was earned with
};
