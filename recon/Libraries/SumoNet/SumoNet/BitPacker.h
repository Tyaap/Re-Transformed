#pragma once

namespace SumoNet
{
class BitPacker
{
public:
	static void UnPackBits(unsigned int* value, unsigned int bits, const unsigned char* data, unsigned int position);  // 0x00474E70
	static void PackBits(const unsigned int& value, unsigned int bits, unsigned char* data, unsigned int position);  // 0x00475150
};
}
