#pragma once

class IWaterCallback
{
public:
    virtual ~IWaterCallback() {} // 0x0046B140
    virtual void ExecuteTask(void*) = 0;
};
