#pragma once

class SlAudio_WwiseCallBackObject
{
public:
    virtual ~SlAudio_WwiseCallBackObject() {} // 0x004F6680
    virtual void OnCallBack(unsigned int, int, unsigned int*, float*) = 0;
};
