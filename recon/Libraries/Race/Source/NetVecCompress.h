#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternion.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

// NetVecCompress.cpp: its free functions
void Pack4DSmallest(unsigned int bits, float a, float b, float c, int& out);                   // 0x008450F0
void Net3DVectorCompress(unsigned int bits, const SlSimdMath::SlVector4& vector, int& out);  // 0x00845780
void Net3DVectorDecompress(unsigned int bits, const int& packed, SlSimdMath::SlVector4& vector);  // 0x00845980
void NetQuaternionCompress(unsigned int bits, const SlSimdMath::SlQuaternion& quaternion, int& out);  // 0x00845BD0
void NetQuaternionDecompress(unsigned int bits, const int& packed, SlSimdMath::SlQuaternion& quaternion);  // 0x00845C70
