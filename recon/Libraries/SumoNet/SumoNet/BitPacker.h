#pragma once

namespace SumoNet {
class BitPacker
{
public:
    static void UnPackBits(unsigned int*, unsigned int, const unsigned char*, unsigned int);  // 0x00474E70
    static void PackBits(const unsigned int&, unsigned int, unsigned char*, unsigned int);  // 0x00475150
};
}
