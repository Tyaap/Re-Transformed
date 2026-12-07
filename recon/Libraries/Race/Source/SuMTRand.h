#pragma once
// Hand-written. The game's random number generators (Libraries/Race/Source/SuMTRand.cpp; the console build's
// RandGame / RandDraw / RandNet): gameplay, presentation only (animations, effects), and the one the
// network game keeps in step between the machines.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"

extern SlQuickRand32 RandGame;        // 0x00B69578
extern SlQuickRand32 RandDraw;        // 0x00B6957C
extern SlQuickRand32 RandNet;         // 0x00B69580
