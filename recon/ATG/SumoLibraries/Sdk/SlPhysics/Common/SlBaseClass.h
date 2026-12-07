#pragma once

class SlEnsureVTableAtZeroOffset
{
public:
    virtual ~SlEnsureVTableAtZeroOffset() {} // 0x008A12D0
};

// No vtable of its own; the number of its virtual functions is unknown.
class SlBaseClass : public SlEnsureVTableAtZeroOffset
{
};
