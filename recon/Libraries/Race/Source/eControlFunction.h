#pragma once
// A control scheme function (eControlFunction): the index of ControlMappingTable::m_entries (kFunctionCount 0x37) and
// ControlMappingTemplate::m_function. Guessed: the names, from what the readers do with the amount
// (BehaviourHuman::UpdateControls / ReadMotionControls, GameCameraChase::OnUpdate, Racer::UpdateMotionSteering,
// BehaviourBase (look back, debug keys), GamePause, WeaponObject_Blast); a steering amount is right minus left, a
// flight one up minus down. Values no code reads have no name.
enum eControlFunction
{
	eControlFunction_Accelerate = 0,
	eControlFunction_Brake = 1,
	eControlFunction_Handbrake = 2,
	eControlFunction_GearUp = 3,
	eControlFunction_GearDown = 5,
	eControlFunction_SteerRight = 6,
	eControlFunction_SteerLeft = 7,
	eControlFunction_MotionRight = 8,
	eControlFunction_MotionLeft = 9,
	eControlFunction_MotionForward = 10,
	eControlFunction_MotionBack = 11,
	eControlFunction_LookBack = 13,
	eControlFunction_Reverse = 22,
	eControlFunction_Pause = 23,
	eControlFunction_SteerRight2 = 25,
	eControlFunction_SteerLeft2 = 26,
	eControlFunction_FlyDown2 = 27,
	eControlFunction_FlyUp2 = 28,
	eControlFunction_DebugPlane = 29,
	eControlFunction_FlyUp = 30,
	eControlFunction_FlyDown = 31,
	eControlFunction_DebugBoat = 34,
	eControlFunction_Drift = 37,
	eControlFunction_UseWeapon = 38,
	eControlFunction_DebugWater = 39,
	eControlFunction_UseWeapon2 = 40,
	eControlFunction_StuntLeft = 42,
	eControlFunction_StuntRight = 43,
	eControlFunction_StuntBack = 44,
	eControlFunction_StuntForward = 45,
	eControlFunction_StuntUp = 46,
	eControlFunction_StuntDown = 47,
	eControlFunction_Share = 54
};
