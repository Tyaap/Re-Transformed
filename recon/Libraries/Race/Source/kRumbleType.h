#pragma once
// Hand-written. A pad rumble event: MotionFXRumble::PostRumbleEvent plays event `strength * 21 + type`
// of the rumble controller, whose events are the RumbleInfo record columns read in this order
// (RumbleInfo::Populate). Names and values from those column names.
enum kRumbleType
{
	kPlay_Pulse_Heavy_Loop = 0,
	kStop_Pulse_Heavy_Loop = 1,
	kPlay_Pulse_Medium_Loop = 2,
	kStop_Pulse_Medium_Loop = 3,
	kPlay_Pulse_Light_Loop = 4,
	kStop_Pulse_Light_Loop = 5,
	kPlay_Rumble_Level_1 = 6,
	kStop_Rumble_Level_1 = 7,
	kPlay_Rumble_Level_1_FallOff = 8,
	kStop_Rumble_Level_1_FallOff = 9,
	kPlay_Rumble_Level_2 = 10,
	kStop_Rumble_Level_2 = 11,
	kPlay_Rumble_Level_2_FallOff = 12,
	kStop_Rumble_Level_2_FallOff = 13,
	kPlay_Rumble_Level_3 = 14,
	kStop_Rumble_Level_3 = 15,
	kPlay_Rumble_Level_3_FallOff = 16,
	kStop_Rumble_Level_3_FallOff = 17,
	kPlay_Rumble_Short_Sml = 18,
	kPlay_Rumble_Short_Med = 19,
	kPlay_Rumble_Short_Lrg = 20,
};
