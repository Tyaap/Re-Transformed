#pragma once
// Hand-written. The controller a vehicle is driven with; it indexes the per-controller tuning in the
// car / boat / plane setups (e.g. "AnalogGradientCurve", "..._WiiClassic", "..._WiiDRC", "..._WiiRemote",
// "..._WiiNunchuk", "..._Vita", "..._3DS" in SlCarSetupSaveLoad, "RudderControl_Power*" in
// SlAeroplaneSetup). The PC build only ever uses Default.
//
// Known: the values and the setup entries they pick. Assumed: the names (the setup suffixes).
enum ePlatformControlType
{
	ePlatformControlType_Default = 0,
	ePlatformControlType_WiiClassic = 1,
	ePlatformControlType_WiiDRC = 2,
	ePlatformControlType_WiiRemote = 3,
	ePlatformControlType_WiiNunchuk = 4,
	ePlatformControlType_Vita = 5,
	ePlatformControlType_3DS = 6,
};
