#pragma once
// Hand-written. The audio swoosh trigger hashes (trigger phantom messages; GameAudioManager maps each to its
// swoosh kind): each HASH_<name> = SumoHash("<name>"), the names being exe strings.
//
// Known: names, values. Assumed: enumerators, the enum unnamed.
enum
{
	HASH_AudioSwoosh_SmallObject_Center = 0x00EBC012,
	HASH_AudioSwoosh_MediumObject_Center = 0x1252C52C,
	HASH_AudioSwoosh_LargeObject_Center = 0xAB734197,
	HASH_AudioSwoosh_SmallObject_Pan = 0x970AA239,
	HASH_AudioSwoosh_MediumObject_Pan = 0xA9D1A11E,
	HASH_AudioSwoosh_LargeObject_Pan = 0x47369D87,
	HASH_AudioSwoosh_EnterTunnel = 0x1F4952AC,
	HASH_AudioSwoosh_ExitTunnel = 0xB0A53070,
};
