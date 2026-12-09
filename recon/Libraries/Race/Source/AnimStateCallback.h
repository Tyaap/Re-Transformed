#pragma once
#include "GenHashTable_AnimationHashes.h"

// an animation state callback: (user data, previous animation, new animation, flags)
typedef void (*AnimStateCallback)(void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int);
