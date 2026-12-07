#pragma once
// Types.h: include (the free-function header WeaponFx_functions.h passes it by value)
// Hand-written. Which of a racer's four weapon effect definitions to use (WeaponFx::FxDefinitionType):
// the index of RacerInfo's m_weaponFxDefs, filled from the vehicle
// columns WeaponFxDef_RCVehicle, _AllStar, _Warp and _Pursuit (GameDatabase.cpp). The enumerator
// names follow those columns (in the original, the constants of the namespace are spelt Context_Main,
// AssetType_Model...). 4 is "none": WeaponObject::GetFxDefinitionType's default and the bound
// GetDefinitionGroupForRacer checks.
namespace WeaponFx
{
	enum FxDefinitionType
	{
		FxDefinitionType_RCVehicle = 0,
		FxDefinitionType_AllStar = 1,
		FxDefinitionType_Warp = 2,
		FxDefinitionType_Pursuit = 3,
		FxDefinitionType_None = 4,
	};
}
