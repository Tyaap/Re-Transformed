#pragma once
// HUD animation and scene hashes (HUDObject show/hide animations, HUDInstance::Create): the SumoHash of the name;
// HUDHash_None is the unset scene / no animation.
// Guessed: the enumerator names, None.
enum GenHashTable_HUDHashes : unsigned int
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
	// further keyframe and position names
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
	HUDHash_BAR_ANIM_START = 0x994A4DA9,
	HUDHash_BAR_ANIM_END = 0x24F71422,
	HUDHash_BAR_FULL_LOOP_START = 0xC5FE0643,
	HUDHash_BAR_FULL_LOOP_END = 0x733E9AA5,
	HUDHash_PULSE_LOOP_ANIM_START = 0x93A28ACD,
	HUDHash_PULSE_LOOP_ANIM_END = 0x52740621,
	HUDHash_LOCK_ACTIVE = 0x49416F04,
	HUDHash_HIT_ANIM_START = 0xE1CD2D82,
	HUDHash_HIT_ANIM_STOP = 0x089379F7,
	HUDHash_SPIN_ANIM_START = 0x4DA344FA,
	HUDHash_SPIN_ANIM_STOP = 0x5F06C5E9,
	HUDHash_FLASH_LOOP_ANIM_START = 0xFC6DB270,
	HUDHash_FLASH_LOOP_ANIM_END = 0x6BE98721,
	HUDHash_LOCK_ON_START = 0x2225D67A,
	HUDHash_LOCK_ON_END = 0xA692600C,
	HUDHash_REVIVE_ANIM_ON_START = 0xA90D9329,
	HUDHash_REVIVE_ANIM_ON_END = 0xFF5834F3,
	HUDHash_REVIVE_LOOP_START = 0xA0413973,
	HUDHash_REVIVE_LOOP_END = 0xCBFD8F31,
	HUDHash_SCALE_END = 0x2E9A7B52,
	HUDHash_LASTMANSTANDING_PASSALL_START = 0x4EE8F54A,
	HUDHash_BACK_ANIM_START = 0xCC2445A5,
	HUDHash_BACK_ANIM_END = 0xF0F37ED3,
	HUDHash_FORWARD_ANIM_START = 0x75CABB5B,
	HUDHash_FORWARD_ANIM_END = 0xF195964B,

	// HUD key frames whose names are not known, given descriptive names from their use. These names do NOT hash to the
	// values: replace an entry with a HUDHash_ enumerator when its real name is found.
	//
	// Guessed: enumerators.
	// the end key of a bar set to a ratio from KEYFRAME_1 (life bar, marker, name tag)
	DESC_KEYFRAME_RATIO_END = 0x3AC155D2,
	DESC_CHAO_PANEL_ON_END = 0xB8FE8137,    // end of the shinobi / chao panel opening (from ANIM_ON_START)
	DESC_WEAPON_MULTIPLE_START = 0x73934B35,    // start of the weapon multiplier badge animation
	DESC_WEAPON_MULTIPLE_END = 0x315BEE8D,    // end of the weapon multiplier badge animation
	DESC_KEYFRAME_RESET = 0xCE343228,        // reset key of the timer / health bar; start of the health bar slide
	DESC_SCALE_START = 0x72D7DF05,           // start of the place counter slide (played to SCALE_END and back)
	DESC_RANGE_KEY_FROM = 0xD1B772B9,        // homing reticule: the range blend, from key
	DESC_RANGE_KEY_TO = 0xF0B36A04,          // homing reticule: the range blend, to key
	DESC_WEAPON_MULTIPLE_FADE_START = 0x78ACADB9, // start of the weapon multiplier badge fade
	DESC_WEAPON_MULTIPLE_FADE_END = 0xED5FEB19, // end of the weapon multiplier badge fade
	DESC_STAR_BAR_FIRED = 0xB842F4B7,        // star bar: the key of the all-star object once fired
	DESC_TUTORIAL_TICK = 0x60B3298D           // tutorial icon: the ticked key
};
