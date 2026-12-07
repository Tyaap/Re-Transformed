#pragma once
// Types.h: include (ControlScheme::GetInputAmount takes it by value)
// Hand-written. A control scheme function (eControlFunction): the index of ControlMappingTable::m_entries
// (kFunctionCount 0x37) and ControlMappingTemplate::m_function. Known: the values each reader asks for.
// Guessed: the names, from what the readers do with the amount (BehaviourHuman::UpdateControls /
// ReadMotionControls, GameCameraChase::OnUpdate, Racer::UpdateMotionSteering, BehaviourBase (look back, debug
// keys), GamePause, WeaponObject_Blast);
// a steering amount is right minus left, a flight one up minus down. Values no code reads have no name.
enum eControlFunction
{
	eControlFunction_Accelerate = 0x00,
	eControlFunction_Brake = 0x01,
	eControlFunction_Handbrake = 0x02,
	eControlFunction_GearUp = 0x03,
	eControlFunction_GearDown = 0x05,
	eControlFunction_SteerRight = 0x06,
	eControlFunction_SteerLeft = 0x07,
	eControlFunction_MotionRight = 0x08,
	eControlFunction_MotionLeft = 0x09,
	eControlFunction_MotionForward = 0x0A,
	eControlFunction_MotionBack = 0x0B,
	eControlFunction_LookBack = 0x0D,
	eControlFunction_Reverse = 0x16,
	eControlFunction_Pause = 0x17,
	eControlFunction_SteerRight2 = 0x19,
	eControlFunction_SteerLeft2 = 0x1A,
	eControlFunction_FlyDown2 = 0x1B,
	eControlFunction_FlyUp2 = 0x1C,
	eControlFunction_DebugPlane = 0x1D,
	eControlFunction_FlyUp = 0x1E,
	eControlFunction_FlyDown = 0x1F,
	eControlFunction_DebugBoat = 0x22,
	eControlFunction_Drift = 0x25,
	eControlFunction_UseWeapon = 0x26,
	eControlFunction_DebugWater = 0x27,
	eControlFunction_UseWeapon2 = 0x28,
	eControlFunction_StuntLeft = 0x2A,
	eControlFunction_StuntRight = 0x2B,
	eControlFunction_StuntBack = 0x2C,
	eControlFunction_StuntForward = 0x2D,
	eControlFunction_StuntUp = 0x2E,
	eControlFunction_StuntDown = 0x2F,
	eControlFunction_Share = 0x36
};
