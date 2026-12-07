#pragma once
// Hand-written: one touch control's layout in HUD::TabletSetup (eight of them, 0x28 bytes each; PC only): its position for the high / medium /
// low control modes, its scale, its XML group name and the HUD object it places. Known: the offsets (TabletSetup ctor, Serialise, GetPosition,
// GetScale). Guessed: the names.
struct TabletSetupLayout
{
	float m_position[3][2];   // +0x00 x, y for modes 0 high, 1 medium, 2 low
	float m_scale[2];         // +0x18 x, y
	const char* m_name;       // +0x20
	int m_object;             // +0x24
};

#ifdef __cplusplus
typedef char TabletSetupLayout_SizeCheck[sizeof(TabletSetupLayout) == 0x28 ? 1 : -1];
#endif
