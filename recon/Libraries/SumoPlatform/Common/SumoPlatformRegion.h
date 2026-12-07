#pragma once
// Types.h: include
// Hand-written. The region of the user's locale (SumoPlatform::m_localeRegion, set by
// SumoPlatform_GetLocaleRegion from its country table; the fields stay int): the type name is the
// original's (Wii U SumoPlatform_Platform::GetRegion(SumoPlatformRegion&)), the enumerator names are
// Guessed from the countries the table gives each value. 7, 10 and 12 are in no table row (VehicleModel's
// logo switch still lists them): Guessed, by their number only.
enum SumoPlatformRegion
{
	SumoPlatformRegion_Unknown = 0,
	SumoPlatformRegion_NorthAmerica = 1,  // CA MX US
	SumoPlatformRegion_Asia = 2,          // HK IN SG RU, the Gulf states, IL LB MY TH
	SumoPlatformRegion_Japan = 3,
	SumoPlatformRegion_China = 4,
	SumoPlatformRegion_Korea = 5,         // KR KP
	SumoPlatformRegion_Taiwan = 6,
	SumoPlatformRegion_Unknown7 = 7,
	SumoPlatformRegion_Europe = 8,        // with TR UA
	SumoPlatformRegion_Oceania = 9,       // AU NZ
	SumoPlatformRegion_Unknown10 = 10,
	SumoPlatformRegion_RestOfWorld = 11,  // South America, ZA BG ID
	SumoPlatformRegion_Unknown12 = 12
};
