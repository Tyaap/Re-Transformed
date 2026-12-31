#pragma once

namespace HUD
{
int SetObjectTextureByRow(unsigned int, unsigned int, unsigned int);  // 0x00712560
void BlendHealthColour(const unsigned char* empty, const unsigned char* half, const unsigned char* full, unsigned char* out, float ratio);  // 0x00713D20
}
