#pragma once
// Hand-written. HUD animation and scene hashes (HUDObject show/hide animations, HUDInstance::Create):
// the game Hash (SumoHash) of the name. The animation and keyframe names are found by hashing the strings of
// the image; None (0x2872282E) is the unset scene / no animation
// (HUDInstance resets its scene hash to it); its string is not known. KEYFRAME_2 .. MULTIPLE (2026-11-16) are
// exe/rpx strings whose hash the HUD code passes as animation keyframes.
//
// Known: the values; the ANIM_* strings. Assumed: the enumerator names, None.
enum GenHashTable_HUDHashes
{
	HUDHash_None = 0x2872282E,
	HUDHash_ANIM_ON_START = 0xB2244A6D,
	HUDHash_ANIM_ON_END = 0x02F0B24C,
	HUDHash_ANIM_OFF_START = 0xC1DD7351,
	HUDHash_ANIM_OFF_END = 0x36A7542B,
	HUDHash_ANIM_START = 0x3E3460A8,
	HUDHash_ANIM_END = 0xF5FDA6B0,
	HUDHash_KEYFRAME_0 = 0x5E391A57,
	HUDHash_KEYFRAME_1 = 0xE2BE7156,
	HUDHash_KEYFRAME_2 = 0xE33AACAE,
	HUDHash_LOOP_START = 0x4240C67E,
	HUDHash_LOOP_END = 0x1DE4ECC9,
	HUDHash_POS_1_START = 0xD2D1935D,
	HUDHash_POS_1 = 0xAFF91553,
	HUDHash_POS_2 = 0x417E03CC,
	HUDHash_POS_3 = 0xFFB6C545,
	HUDHash_LOCK_ON = 0x7EAF3891,
	HUDHash_MULTIPLE = 0x312A12A5,
	// keyframe names from the game strings and numbered candidates
	HUDHash_0 = 0x0DFD409F,
	HUDHash_1 = 0xB45416CB,
	HUDHash_100 = 0x1DA492C9,
	HUDHash_2 = 0x98CF8085,
	HUDHash_16 = 0x406BABF5,
	HUDHash_20 = 0x9EDC4FD6,
	HUDHash_KEYFRAME_8 = 0x35E134FE,
	HUDHash_KEYFRAME_9 = 0xDAB8A06D,
	HUDHash_OFF = 0xFBC94A42,
	HUDHash_ON = 0x74E7E7BC,
	HUDHash_POS_0 = 0xA3BD5DF1,
	HUDHash_POS_10 = 0x7906B56F,
	HUDHash_POS_1_END = 0x05D7F126,
	HUDHash_POS_2_END = 0xB48A5C4A,
	HUDHash_POS_2_START = 0x200AF360,
	HUDHash_POS_3_END = 0xDA28F23E,
	HUDHash_POS_4_END = 0xFFEF558F,
	HUDHash_POS_3_START = 0xA34B5E5A,
	HUDHash_POS_4 = 0x4318364C,
	HUDHash_POS_4_START = 0x66D7D1CC,
	HUDHash_POS_5 = 0x1D80CCB4,
	HUDHash_POS_5_END = 0xB6C517AB,
	HUDHash_POS_5_START = 0x85628F73,
	HUDHash_POS_6 = 0xFCC7C572,
	HUDHash_POS_7 = 0x37DE03DA,
	HUDHash_POS_8 = 0x8BCF9AC2,
	HUDHash_POS_9 = 0x71C88B30,
	HUDHash_SINGLE = 0xF45FC16E,
};
