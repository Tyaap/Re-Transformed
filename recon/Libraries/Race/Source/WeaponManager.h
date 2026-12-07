#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "WeaponManagerTypes.h"
#include "WeaponQueuedLaunch.h"
#include "Libraries/Race/Source/RacingGame/AllStarCoinManager.h"
#include "WeaponRemoteFiring.h"
#include "NetMessage_ContinualFiring.h"
#include "RCHomingVehicleSetup.h"
#include "Libraries/Race/Source/RacingGame/WeaponSurfaceTypes.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/WeaponSetup_Mine.h"
#include "Libraries/Race/Source/WeaponSetup.h"

class NetMessage_ChangeNavLine;
class NetMessage_DestroyWeapon;
class NetMessage_DetonateWeapon;
class NetMessage_EvadeWeapon;
class NetMessage_LaunchWeapon;
class NetMessage_RacerCollision;
class Racer;
class WeaponAutoAimSetup;
class WeaponSetupManager;
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace SlSimdMath { class SlVector4; }

class WeaponManager
{
public:
    void OnNetMessage_WeaponChangeNavLine(NetMessage_ChangeNavLine *message);
    void OnNetMessage_ContinualFiring(const NetMessage_ContinualFiring *);
    void RecheckFirstPlaceAttackLines();
    static WeaponSetupManager *m_weaponSetupManager;  // 0x00BCF940
    static float m_fPushAndHoldTriggerTime;  // 0x00B69518
    static int IsTypeContinualFiring(int type);  // 0x0045FC10 folded into Race_GameTypeBase::OverridePositionsAsSecondary on PC; returns 0
    static int IsUniqueWeapon(unsigned int);  // 0x006C2B00
    static void CreateSetupManager();  // 0x006CC570
    static void Serialise();  // 0x006CC620
    bool ShieldCanCollectWeapon(int, unsigned int);  // 0x006CC700
    static int GetMinConcurrentShotsForWeapon(WeaponType, const Racer*);  // 0x006CC770
    static int GetMaxConcurrentShotsForWeapon(WeaponType, const Racer*);  // 0x006CC810
    static int GetDefaultShotsForWeapon(WeaponType, const Racer*);  // 0x006CC8C0
    void LaunchEX(WeaponLaunchProperties*);  // 0x006CC960
    void SendNetMessage_DestroyWeapon(WeaponObject*, Racer*);  // 0x006CCA50
    void SendNetMessage_EvadeWeapon(Racer*, WeaponObject*, unsigned int, unsigned int);  // 0x006CCB00
    void NotifyWeaponTypeOfEvadeMessage(WeaponObject*, Racer*, unsigned int, unsigned int);  // 0x006CCBA0 [callers2]
    void SendNetMessage_DetonateWeapon(WeaponObject*, unsigned int);  // 0x006CCC30
    void OnNetMessage_DetonateWeapon(NetMessage_DetonateWeapon*);  // 0x006CCCC0
    // OnNetMessage_ContinualFiring(const NetMessage_ContinualFiring*);  // 0x006CCD10
    void OnNetMessage_EndContinualFiring(Racer*);  // 0x006CCD90
    // OnNetMessage_WeaponChangeNavLine(NetMessage_ChangeNavLine*);  // 0x006CCDB0
    void SendNetMessage_WeaponChangeTarget(WeaponObject*, Racer*);  // 0x006CCDF0
    void OnNetMessage_WeaponChangeTarget(::NetMessage_RacerCollision*);  // 0x006CCE90 [scored]
    int GetWeaponDefaultDirection(WeaponType, WeaponSurfaceTypes, Racer*, unsigned int&);  // 0x006CCF40
    const WeaponAutoAimSetup* GetAimAssistSetupPtr(WeaponType, const Racer*);  // 0x006CD020
    int GetMainWeaponTypeForAlt(int);  // 0x006CD0E0
    int GetAltWeaponTypeFromMainType(WeaponType);  // 0x006CD180 [callgraph2]
    int IsWeaponFiringBackwards(int, unsigned int, Racer*);  // 0x006CD200
    WeaponObject* CreateWeaponObject(WeaponType);  // 0x006CD2B0
    void ShieldHit(Racer*, int, const SlSimdMath::SlVector4&, Racer*);  // 0x006CD300
    void ShieldHitNonWeapon(Racer*, const SlSimdMath::SlVector4&);  // 0x006CD430
    void GetClosestWeaponsTargetedAtPlayer(Racer*, WeaponObject**, unsigned int, unsigned int&);  // 0x006CD4E0
    int GetActiveWeaponsOfType(int);  // 0x006CD5B0
    void GetActiveWeaponsFromLaunchGroup(Racer*, int, WeaponObject**, int, int&);  // 0x006CD600
    int GetNumActiveWeapons(unsigned int);  // 0x006CD680
    WeaponObject * GetActiveWeapon(unsigned int, Racer*);  // 0x006CD6D0
    WeaponObject * FindExistingWeapon(Racer*, unsigned int);  // 0x006CD720
    WeaponObject * GetFirstActiveWeapon(unsigned int&);  // 0x006CD770
    WeaponObject* GetNextActiveWeapon(unsigned int&);  // 0x006CD7B0
    void OnNetMessage_EvadeWeapon(NetMessage_EvadeWeapon*);  // 0x006CD800 [scored]
    void SendNetMessage_WeaponChangeNavLine(WeaponObject*, Siff::NavData::NavRacingLine*);  // 0x006CD8A0
    void KillAllWeapons();  // 0x006CD950
    // RecheckFirstPlaceAttackLines();  // 0x006CD9A0
    void Reset();  // 0x006CDCB0 [scored]
    int Launch(WeaponLaunchProperties*);  // 0x006CDE20
    void Update(float);  // 0x006CE060 [fp-callees]
    int AttemptExtendWeapon(Racer*, unsigned int);  // 0x006CE2A0
    int DoLaunchWeapon(WeaponLaunchProperties*);  // 0x006CE300
    void DestroyWeapon(WeaponObject*, Racer*);  // 0x006CE4C0
    void WeaponTimeUp(WeaponObject*);  // 0x006CE510 [scored]
    void PlayWeaponAllocationAnnouncerShout(WeaponType, unsigned int, unsigned int);  // 0x006CE610 [const]
    void OnPostIntegrate(float);  // 0x006CE890 [callers2]
    int OnNetMessage_LaunchWeapon(NetMessage_LaunchWeapon*);  // 0x006CE9E0 [callers2]
    void OnNetMessage_DestroyWeapon(NetMessage_DestroyWeapon*);  // 0x006CEA90
    ~WeaponManager();  // 0x006CEBB0
    static void DestroySetupManager();  // 0x006CECF0
    void Init();  // 0x006CED30
    WeaponManager();  // 0x006CEF00
    void Create(unsigned int);  // 0x006CF000

    char m_unknown0[0x4];
    float m_unknown4; // +0x4
    char m_unknown8[0x4];
    float m_unknownC; // +0xC
    float m_unknown10; // +0x10
    WeaponFixedPool<WeaponObject> m_pool; // +0x14
    WeaponQueuedLaunch m_launchQueue[10]; // +0x20
    int m_unknown7A0; // +0x7A0
    SePtr<SeInstanceNode > m_pEffectsNode; // +0x7A4
    SePtr<SeNodeBase > m_unknown7AC; // +0x7AC
    char m_unknown7B4[0x8];
    int m_activeCount; // +0x7BC
    int m_running; // +0x7C0
    int m_unknown7C4; // +0x7C4
    WeaponRemoteFiring m_remoteFiring[10]; // +0x7C8
    WeaponLauncherManager m_launchers; // +0x868
    WeaponObjectCallback m_pLaunchCallback; // +0x8F4
    WeaponObjectCallback m_pDestroyCallback; // +0x8F8
    int m_forceReload; // +0x8FC
    unsigned int m_fireworkCounts[10]; // +0x900
    AllStarCoinManager m_allStarCoins; // +0x930
};

class SlXMLAttribute;

class WeaponSetup_MineGroup : public WeaponSetup
{
public:
    // drops its three curves (+0x554, +0x37C, +0x1A4); the weapon setup base has nothing to do
    virtual ~WeaponSetup_MineGroup() {} // 0x006CDB00

    WeaponSetup_MineGroup();

    // ~WeaponSetup_MineGroup();  // 0x006CDA80
    // WeaponSetup_MineGroup();  // 0x007F2470
    void Serialise(SlXMLAttribute*, const char*, unsigned int);  // 0x008B2FE0

    WeaponSetup_Mine m_land; // +0x4
    WeaponSetup_Mine m_water; // +0x1DC
    WeaponSetup_Mine m_air; // +0x3B4
};
