#pragma once
// Hand-written. Which key frame properties of a Sumo Tool (Siff) object the game sets itself
// (SetOverrideType): CKeyFrameEntry::GetKeyFrameFromIndex leaves each flagged property
// alone and interpolates the others. A set of flags; Colour is the four colour channels.
// Known: the bits (GetKeyFrameFromIndex). Assumed: the enumerator names.
enum OverrideType
{
	OverrideType_None = 0x000,
	OverrideType_Position = 0x002,
	OverrideType_Rotation = 0x004,
	OverrideType_Scale = 0x008,
	OverrideType_Red = 0x010,
	OverrideType_Green = 0x020,
	OverrideType_Blue = 0x040,
	OverrideType_Alpha = 0x080,
	OverrideType_Colour = 0x0F0,
	OverrideType_Depth = 0x100,
};
