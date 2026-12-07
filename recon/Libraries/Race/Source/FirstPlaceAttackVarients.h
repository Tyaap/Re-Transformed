#pragma once
// Hand-written. The first place attack setup variants (WeaponSetupManager::Get1stPlaceAttackSetup
// 0x007F2A80 indexes m_firstPlaceAttacks; Serialise1stPlaceAttackVariants 0x007F2BE0 reads them from the
// XML groups "First_Place_Attack" and "First_Place_Attack_Rear").
//
// Known: the values and their XML groups. Assumed: the names.
enum FirstPlaceAttackVarients
{
	FirstPlaceAttackVarients_Normal = 0,
	FirstPlaceAttackVarients_Rear = 1,
};
