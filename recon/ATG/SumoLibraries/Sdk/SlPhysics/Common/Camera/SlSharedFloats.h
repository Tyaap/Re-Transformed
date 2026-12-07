#pragma once
// The shared float constants several objects load from data (non-const: the code loads them from .data,
// a literal compiles to an immediate store instead). Defined in SeToneMappingRefNode_Attributes.cpp (0.3),
// SlBoatBuoyancy.cpp (0.75) and SlBoatSetup.cpp (7). The header name is a guess.
extern float g_SlSharedFloat_0_3;   // 0x00BC3190 (0.3)
extern float g_SlSharedFloat_0_75;  // 0x00BC3408 (0.75)
extern float g_SlSharedFloat_7;     // 0x00BC04AC (7.0)
