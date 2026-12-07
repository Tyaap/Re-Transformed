#pragma once
// Hand-written. SlColourStatic<T>: named colour constants of a colour type. Known from the original's symbol
// SlColourStatic<SlColourf<0, 1, 2, 3> >::WHITE (static data filled by a static initialiser). WHITE is (1, 1, 1, 1) and its
// data comes from the image; recon/ATG/SumoLibraries/Sdk/SlCore/Common/SlColour.cpp defines it.
// SlColourStatic<SlColour<0, 1, 2, 3> >::WHITE is the byte colour 0xFFFFFFFF.
// The table holds a 0xA0 block per colour: four variants (opaque, _AOVR2 / _AOVR4 / _AOVR8 = alpha
// over 2 / 4 / 8) of 0x28 bytes each, holding the SlColour<0, 1, 2, 3>, SlColour<2, 1, 0, 3>, SlColourf<0, 1, 2, 3> and
// SlColourf<2, 1, 0, 3> copies.
// Not verified against the running game.
#include "SlCore/Common/SlColour.h"
#include "SlCore/Common/SlColourf.h"

template <class T>
struct SlColourStatic
{
	static T WHITE;
	static T WHITE_AOVR2;
	static T WHITE_AOVR4;
	static T WHITE_AOVR8;
	static T BLACK;
	static T BLACK_AOVR2;
	static T BLACK_AOVR4;
	static T BLACK_AOVR8;
	static T GREY;
	static T GREY_AOVR2;
	static T GREY_AOVR4;
	static T GREY_AOVR8;
	static T DARKGREY;
	static T DARKGREY_AOVR2;
	static T DARKGREY_AOVR4;
	static T DARKGREY_AOVR8;
	static T LIGHTGREY;
	static T LIGHTGREY_AOVR2;
	static T LIGHTGREY_AOVR4;
	static T LIGHTGREY_AOVR8;
	static T RED;
	static T RED_AOVR2;
	static T RED_AOVR4;
	static T RED_AOVR8;
	static T GREEN;
	static T GREEN_AOVR2;
	static T GREEN_AOVR4;
	static T GREEN_AOVR8;
	static T BLUE;
	static T BLUE_AOVR2;
	static T BLUE_AOVR4;
	static T BLUE_AOVR8;
	static T CYAN;
	static T CYAN_AOVR2;
	static T CYAN_AOVR4;
	static T CYAN_AOVR8;
	static T YELLOW;
	static T YELLOW_AOVR2;
	static T YELLOW_AOVR4;
	static T YELLOW_AOVR8;
	static T MAGENTA;
	static T MAGENTA_AOVR2;
	static T MAGENTA_AOVR4;
	static T MAGENTA_AOVR8;
	static T ORANGE;
	static T ORANGE_AOVR2;
	static T ORANGE_AOVR4;
	static T ORANGE_AOVR8;
	static T LIMEGREEN;
	static T LIMEGREEN_AOVR2;
	static T LIMEGREEN_AOVR4;
	static T LIMEGREEN_AOVR8;
};
