#pragma once
#include "ProgressRecord.h"

class Progress
{
public:
    void Reset();  // 0x007FC4F0

    unsigned int m_header[35]; // +0x0
    ProgressRecord m_records[10]; // +0x8C
};
