#pragma once

class SlEnsureVTableAtZeroOffset
{
public:
	virtual ~SlEnsureVTableAtZeroOffset() {} // 0x008A12D0
};

class SlBaseClass : public SlEnsureVTableAtZeroOffset
{
};
