// A colour of four bytes; moving it towards another truncates each channel (the x87 cast, as in the image).
//
// The name is descriptive.
#include "SlCore/Common/SlColour.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"

// SlColourStatic<SlColourf<0, 1, 2, 3> >::WHITE: opaque white (1, 1, 1, 1).
template <> SlColourfRGBA SlColourStatic<SlColourfRGBA>::WHITE(1.0f, 1.0f, 1.0f, 1.0f);  // 0x00B11F44

// SlColourStatic<SlColour<0, 1, 2, 3> >::WHITE: the opaque white byte colour (0xFFFFFFFF).
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::WHITE(0xFFFFFFFFu);  // 0x00B11F3C
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::WHITE_AOVR2(0x7FFFFFFFu);  // 0x00B11F64
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::BLACK(0xFF000000u);  // 0x00B11FDC
template <> SlColourfRGBA SlColourStatic<SlColourfRGBA>::BLACK(0.0f, 0.0f, 0.0f, 1.0f);  // 0x00B11FE4
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::BLACK_AOVR8(0x1F000000u);  // 0x00B12054
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::GREY(0xFF7F7F7Fu);  // 0x00B1207C
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::DARKGREY(0xFF3F3F3Fu);  // 0x00B1211C
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::LIGHTGREY(0xFFBFBFBFu);  // 0x00B121BC
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::RED(0xFF0000FFu);  // 0x00B1225C
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::RED_AOVR2(0x7F0000FFu);  // 0x00B12284
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::GREEN(0xFF00FF00u);  // 0x00B122FC
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::BLUE(0xFFFF0000u);  // 0x00B1239C
template <> SlColourfRGBA SlColourStatic<SlColourfRGBA>::BLUE(0.0f, 0.0f, 1.0f, 1.0f);  // 0x00B123A4
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::CYAN(0xFFFFFF00u);  // 0x00B1243C
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::YELLOW(0xFF00FFFFu);  // 0x00B124DC
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::MAGENTA(0xFFFF00FFu);  // 0x00B1257C
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::ORANGE(0xFF007FFFu);  // 0x00B1261C
template <> SlColourRGBA SlColourStatic<SlColourRGBA>::LIMEGREEN(0xFF00FF7Fu);  // 0x00B126BC
template <> SlColourfRGBA SlColourStatic<SlColourfRGBA>::LIMEGREEN(0.5f, 1.0f, 0.0f, 1.0f);  // 0x00B126C4

void SlColour_Lerp(unsigned char* colour, const unsigned char* to, float t)
{
	colour[0] = static_cast<unsigned char>(static_cast<float>(colour[0]) + t * static_cast<float>(static_cast<int>(to[0]) - static_cast<int>(colour[0])));
	colour[1] = static_cast<unsigned char>(static_cast<float>(static_cast<int>(to[1]) - static_cast<int>(colour[1])) * t + static_cast<float>(colour[1]));
	colour[2] = static_cast<unsigned char>(static_cast<float>(static_cast<int>(to[2]) - static_cast<int>(colour[2])) * t + static_cast<float>(colour[2]));
	colour[3] = static_cast<unsigned char>(t * static_cast<float>(static_cast<int>(to[3]) - static_cast<int>(colour[3])) + static_cast<float>(colour[3]));
}
