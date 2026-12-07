#pragma once
// Hand-written. The weapon manager's object pool (WeaponFixedPool.h) and its weapon callbacks.
#include "Libraries/Race/Source/RacingGame/WeaponFixedPool.h"

class WeaponObject;

// a plain function told about a weapon (the manager's launch and destroy callbacks)
typedef void (*WeaponObjectCallback)(WeaponObject*);
