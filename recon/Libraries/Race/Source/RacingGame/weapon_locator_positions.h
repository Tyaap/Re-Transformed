#pragma once
// A weapon launcher's fire point: WeaponLauncherBase::GetLocator finds the vehicle entity's "se_locator_firepointfront"
// / "...rear" / "...left" / "...right" node by it. Guessed: the enumerator names.
enum weapon_locator_positions
{
	weapon_locator_position_Front = 0,
	weapon_locator_position_Rear = 1,
	weapon_locator_position_Left = 2,
	weapon_locator_position_Right = 3,
};
