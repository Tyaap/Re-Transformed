#pragma once
// Hand-written. Which set of weapon slots a racer's Inventory uses (Inventory::SetActiveContext
// 0x006CC110, SetTotalSlots, OnTransform): one per vehicle (Racer sets it from the drive mode on a
// transform, RacerAllStarPower on leaving its all star power) and AllStar while the all star power runs.
//
// Known: the values and when they are set. Assumed: the names.
enum inventory_context
{
	inventory_context_Car = 0,
	inventory_context_Plane = 1,
	inventory_context_Boat = 2,
	inventory_context_AllStar = 3,
};
