#pragma once
#include "SlMemory/Common/SlMemory.h"

class SeNodeBase;

class SePtrBase
{
public:
    void Release();  // 0x006681C0

    SeNodeBase * m_pNode; // +0x0
};
