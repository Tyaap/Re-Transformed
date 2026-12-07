#pragma once
#include "RacerNetworkService.h"

class RacerNetReplayService : public RacerNetworkService
{
public:
    virtual ~RacerNetReplayService(); // 0x00818CD0
    virtual void InitialiseService() override; // 0x00818D10
    virtual void UpdateServicePostIntegrate(float) override; // 0x00818BE0
    virtual void InitNetworkMethod() override; // 0x00818B40
    virtual unsigned int GetUIntTime() override; // 0x00818C90
    virtual float GetFloatTime() override; // 0x00818C80

    RacerNetReplayService();  // 0x00818B20
    void Rewind();  // 0x00818C60

    float m_replayTime; // +0xD8
};
