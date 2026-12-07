#pragma once
#include "ServiceBase.h"

class Message;

class RacerAirShield : public ServiceBase
{
public:
    virtual ~RacerAirShield(); // 0x008B8770
    virtual void OnMsg(Message*) override; // 0x0068CB30
    virtual void InitialiseService(); // 0x0075B850
    virtual void SetServiceObject(void*); // 0x008B8730
    virtual void PreUpdateService(float); // 0x0068CB30
    virtual void UpdateService(float); // 0x008B86D0
    virtual void PostUpdateService(float); // 0x0068CB30
    virtual void UpdateServicePreIntegrate(float); // 0x0068CB30
    virtual void UpdateServicePostIntegrate(float); // 0x0068CB30
    virtual void SynchronisedUpdateService(); // 0x0075B850
    virtual void Render(); // 0x0075B850
    virtual void OnGameStop(); // 0x0075B850

    RacerAirShield();  // 0x008B8740 [file-fp]

    float m_maxCharge; // +0x14
    float m_charge; // +0x18
    float m_rechargeDelay; // +0x1C
    void * m_pServiceObject; // +0x20
};
