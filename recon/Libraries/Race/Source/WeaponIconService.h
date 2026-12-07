#pragma once
#include "ServiceBase.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "SeCore/Common/SePtr.h"
#include "string.h"

class Message;
class Racer;
class WeaponIconAnim;

class WeaponIconService : public ServiceBase
{
public:
    virtual ~WeaponIconService(); // 0x007F9E00
    virtual void OnMsg(Message*) override; // 0x0068CB30
    virtual void InitialiseService(); // 0x007FAA40
    virtual void SetServiceObject(void*); // 0x00609E50
    virtual void UpdateService(float); // 0x0068CB30
    virtual void UpdateServicePostIntegrate(float); // 0x007FA2E0
    virtual void Render(); // 0x0075B850

    void Deactivate();  // 0x007F9E40
    void Activate(WeaponType);  // 0x007FA730
    WeaponIconService();  // 0x007FA9F0 [file-fp]

    Racer * m_pRacer; // +0x14
    int m_ready; // +0x18
    WeaponIconAnim * m_pAnim; // +0x1C
    int m_playing; // +0x20
};

class GameEffectAnimation;
class SeNodeBase;

class WeaponIconAnim
{
public:
    WeaponIconAnim() : m_pEffect(0), m_pRacer(0) { memset(m_models, 0, sizeof(m_models)); }
    void Reset() { m_icon = -1; m_angle = 0.0f; DisableModels(); }
    SePtr<SeNodeBase > GetModel(unsigned int) const;  // 0x007FA300
    SePtr<SeNodeBase > GetModelForWeapon(unsigned int) const;  // 0x007FA4A0
    void DisableModels();  // 0x007FA340
    void Stop();  // 0x007F9DC0
    void Update(float);  // 0x007F9E90
    // GetModel(unsigned int);  // 0x007FA300
    // DisableModels();  // 0x007FA340
    // GetModelForWeapon(unsigned int);  // 0x007FA4A0
    int Play(WeaponType);  // 0x007FA530
    void Create(Racer*);  // 0x007FA7A0

    SePtr<SeNodeBase > m_models[16]; // +0x0
    GameEffectAnimation * m_pEffect; // +0x80
    Racer * m_pRacer; // +0x84
    int m_icon; // +0x88
    float m_angle; // +0x8C
};
