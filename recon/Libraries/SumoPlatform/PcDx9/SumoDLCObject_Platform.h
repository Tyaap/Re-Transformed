#pragma once
#include "Libraries/SumoPlatform/Common/SumoDLCObject_Platform_Base.h"

class SumoUser;

class SumoDLCObject_Platform : public SumoDLCObject_Platform_Base
{
public:
    virtual int Update(SumoUser*) override; // 0x0048C2B0
    virtual ~SumoDLCObject_Platform(); // 0x0048C2E0

    // ~SumoDLCObject_Platform();  // 0x0048C3C0
};
