#pragma once
// Hand-written. A racer's vehicle forms: the index of its vehicle models, drivers and entities
// (Racer::GetVehicleModel / GetEntity, Driver::CreateDriverModel: the car, boat, plane and transform
// animation files). Current asks Racer::GetEntity for the form in use (the transform
// service's current form); any other value there gives the car.
// Known: the values (Driver::Create passes the car, boat, plane and transform files with 0, 2, 1, 3;
// the slip streams Slip_Car_/Slip_Boat_/Slip_Plane_ the models 0, 2, 1). Assumed: the enumerator
// names.
enum eVehicleTypes
{
	eVehicleType_Car = 0,
	eVehicleType_Plane = 1,
	eVehicleType_Boat = 2,
	eVehicleType_Transform = 3,
	eVehicleType_Current = 4,
};

// The race code's flags in a body's m_userFlags: which vehicle form's body it is (VehicleModel sets one when it
// makes the body; each collision response tests its own) and the ball-and-chain links (BallOnChain).
// Known: the values. Guessed: the names.
enum RacerBodyUserFlags
{
	kBodyUser_Car = 0x10,
	kBodyUser_Boat = 0x20,
	kBodyUser_Plane = 0x40,
	kBodyUser_Vehicle = 0x70,           // any of the three
	kBodyUser_Chain = 0x40000
};
