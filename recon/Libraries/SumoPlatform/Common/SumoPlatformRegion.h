#pragma once
// The region of the user's locale (SumoPlatform::m_localeRegion, set by
// SumoPlatform_GetLocaleRegion from its country table; the fields stay int): the type name is the
// original's, the enumerator names are
// Guessed from the countries the table gives each value. 7, 10 and 12 are in no table row (VehicleModel's
// logo switch still lists them): RestOfAsia and RestOfEurope are Guessed from their place after the Asian countries and after
// Oceania and the logo each gets; what 12 is, is not known.
enum SumoPlatformRegion
{
	SumoPlatformRegion_Unknown = 0,
	SumoPlatformRegion_NorthAmerica = 1,  // CA MX US
	SumoPlatformRegion_Asia = 2,          // HK IN SG RU, the Gulf states, IL LB MY TH
	SumoPlatformRegion_Japan = 3,
	SumoPlatformRegion_China = 4,
	SumoPlatformRegion_Korea = 5,         // KR KP
	SumoPlatformRegion_Taiwan = 6,
	SumoPlatformRegion_RestOfAsia = 7,
	SumoPlatformRegion_Europe = 8,        // with TR UA
	SumoPlatformRegion_Oceania = 9,       // AU NZ
	SumoPlatformRegion_RestOfEurope = 10,
	SumoPlatformRegion_RestOfWorld = 11,  // South America, ZA BG ID
	SumoPlatformRegion_Unknown12 = 12
};
