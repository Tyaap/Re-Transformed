#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/WeaponSurfaceTypes.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"

class GameEffectParticleSystem;
class SeInstanceTransformNode;
class WeaponLaunchProperties;
class WeaponObject;
class WeaponSetup_Explosion;

class WeaponObject_Explosion
{
public:
    virtual ~WeaponObject_Explosion(); // 0x007E9660

    void SendBlastScoringMoveMessage();  // 0x007E9340 [const]
    void Update(float);  // 0x007E93B0 [file-fp]
    void Init(WeaponLaunchProperties*);  // 0x007E9440 [fp-callees]
    void Destroy();  // 0x007E9510 [file-fp]
    void AddEffects_Explosion(GenHashTable_GameEffectHashes);  // 0x007E9540 [fp-callees]
    WeaponObject_Explosion();  // 0x007E95F0
    void AddEffects_Explosion(WeaponLaunchProperties*);  // 0x007E96B0 [scored]

    WeaponObject * m_pWeaponObject; // +0x4
    const WeaponSetup_Explosion * m_pSetup; // +0x8
    WeaponSurfaceTypes m_surfaceType; // +0xC
    GameEffectParticleSystem * m_pParticleSystem; // +0x10
    SePtr<SeInstanceTransformNode > m_pBodyLocator; // +0x14
};
