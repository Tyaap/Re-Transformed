#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"

class Racer;
namespace SlSimdMath { class SlVector4; }

class DroppedAllStarCoin
{
public:
    void SetNodes(SePtr<WeaponPodInstanceNode > node, SePtr<SeInstanceTransformNode > extra);
    // SetNodes(SePtr<WeaponPodInstanceNode>, SePtr<SeInstanceTransformNode>);  // 0x006D1930
    void Reset();  // 0x006D19F0
    void Update(float);  // 0x006D1B70
    DroppedAllStarCoin();  // 0x006D2850
    ~DroppedAllStarCoin();  // 0x0077E830

    SePtr<WeaponPodInstanceNode > m_node; // +0x0
    SePtr<SeInstanceTransformNode > m_extraNode; // +0x8
    unsigned int m_live; // +0x10
    SlSimdMath::SlVector4 m_start; // +0x20
    SlSimdMath::SlVector4 m_position; // +0x30
    float m_age; // +0x40
    float m_bounceHeight; // +0x44
    SlSimdMath::SlVector4 m_up; // +0x50
    SlSimdMath::SlVector4 m_forward; // +0x60
    Racer * m_pDropper; // +0x70
    SlSimdMath::SlVector4 m_velocity; // +0x80
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class AllStarCoinSetup;
class SlXMLAttribute;

class AllStarCoinManager
{
public:
    DroppedAllStarCoin *AllocateCoin();
    void Shutdown();
    static AllStarCoinSetup m_setup;  // 0x00B69A20
    // ~AllStarCoinManager();  // 0x006CEB30
    SlSimdMath::SlVector4 CalcCoinEndPosition(Racer&);  // 0x006D1710
    static void Serialise(SlXMLAttribute*, unsigned int);  // 0x006D18D0 [fp-callees]
    void Reset();  // 0x006D2120
    // Shutdown();  // 0x006D22D0
    void CreateCoinPool();  // 0x006D23B0
    AllStarCoinManager();  // 0x006D28A0 [file-fp]
    void Create();  // 0x006D2930
    void Update(float);  // 0x006D2940
    // AllocateCoin();  // 0x006D2A00
    void OnMessage_DropAllStarCoins(Racer*, unsigned int, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int);  // 0x006D2A90
    void SendMessage_DropAllStarCoins(Racer&, unsigned int);  // 0x006D2D70
    int DropCoins(Racer&, unsigned int);  // 0x006D2DE0

    int m_enabled; // +0x0
    DroppedAllStarCoin m_coins[16]; // +0x10
    unsigned int m_active; // +0x910
    SePtr<SeInstanceTransformNode > m_coinPool; // +0x914
};

class AllStarCoinSetup
{
public:
    AllStarCoinSetup() : m_debugRender(0), m_coinDropDistance(5.0f), m_coinBounceHeight(1.5f), m_coinTimeToLand(1.0f), m_coinLifetime(30.0f), m_coinRecollectDisableTime(1.5f), m_coinModelScale(2.0f), m_coinModelOffset(-0.65f), m_coinVelocityFadeTime(1.0f), m_staticCoinRespawnTime(1.0f) { m_coinCollisionBox = SlSimdMath::SlVec(2.8f, 2.8f, 0.4f, 0.0f); }  // inline on the PC (the vector is the dynamic initializer's store)
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x006D14E0

    unsigned int m_debugRender; // +0x0
    float m_coinDropDistance; // +0x4
    float m_coinBounceHeight; // +0x8
    float m_coinTimeToLand; // +0xC
    float m_coinLifetime; // +0x10
    float m_coinRecollectDisableTime; // +0x14
    SlSimdMath::SlVector4 m_coinCollisionBox; // +0x20
    float m_coinModelScale; // +0x30
    float m_coinModelOffset; // +0x34
    float m_coinVelocityFadeTime; // +0x38
    float m_staticCoinRespawnTime; // +0x3C
};
