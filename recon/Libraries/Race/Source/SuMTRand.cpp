// Libraries/Race/Source/SuMTRand.cpp -- the game's random number generators (the console build's file
// Libraries\Race\Source\SuMTRand.cpp, whose static initializer seeds all three with 0x12345678.)
#include "SuMTRand.h"

SlQuickRand32 RandGame;               // 0x00B69578
SlQuickRand32 RandDraw;               // 0x00B6957C
SlQuickRand32 RandNet;                // 0x00B69580
