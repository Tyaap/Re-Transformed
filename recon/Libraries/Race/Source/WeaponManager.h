#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "WeaponManagerTypes.h"
#include "WeaponQueuedLaunch.h"
#include "Libraries/Race/Source/RacingGame/AllStarCoinManager.h"
#include "WeaponRemoteFiring.h"
#include "NetMessage_ContinualFiring.h"
#include "WeaponSetup_RCHomingMissile.h"
#include "Libraries/Race/Source/RacingGame/WeaponSurfaceTypes.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"
#include "WeaponSetup_Mine.h"
#include "WeaponSetup.h"

class ShieldManager;

class NetMessage_ChangeNavLine;
class NetMessage_DestroyWeapon;
class NetMessage_DetonateWeapon;
class NetMessage_EvadeWeapon;
class NetMessage_LaunchWeapon;
class NetMessage_RacerCollision;
class Racer;
class WeaponTargetLocatorSetup;
class WeaponSetupManager;
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace SlSimdMath { class SlVector4; }

class WeaponManager
{
public:
	void OnNetMessage_WeaponChangeNavLine(NetMessage_ChangeNavLine* message);  // 0x006CCDB0
	void OnNetMessage_StartContinualFiring(const NetMessage_ContinualFiring* message);  // 0x006CCD10
	void RespondToRacingLinesDisabled();  // 0x006CD9A0
	static WeaponSetupManager* m_weaponSetupManager;  // 0x00BCF940
	static float m_fPushAndHoldTriggerTime;  // 0x00B69518
	static int IsTypeContinualFiring(int type);  // 0x0045FC10
	static int IsUniqueWeapon(unsigned int type);  // 0x006C2B00
	static void CreateSetupManager();  // 0x006CC570
	static void Serialise();  // 0x006CC620
	bool ShieldCanCollectWeapon(int type, unsigned int fromOwner);  // 0x006CC700
	static int GetMinConcurrentShotsForWeapon(WeaponType weapon, const Racer* racer);  // 0x006CC770
	static int GetMaxConcurrentShotsForWeapon(WeaponType weapon, const Racer* racer);  // 0x006CC810
	static int GetDefaultShotsForWeapon(WeaponType weapon, const Racer* racer);  // 0x006CC8C0
	void SendNetMessage_LaunchWeapon(WeaponLaunchProperties* launch);  // 0x006CC960
	void SendNetMessage_DestroyWeapon(WeaponObject* weapon, Racer* destroyer);  // 0x006CCA50
	void SendNetMessage_EvadeWeapon(Racer* racer, WeaponObject* weapon, unsigned int destroyWeapon, unsigned int evaded);  // 0x006CCB00
	void NotifyWeaponTypeOfEvadeMessage(WeaponObject* weapon, Racer* racer, unsigned int destroyed, unsigned int award);  // 0x006CCBA0
	void SendNetMessage_DetonateWeapon(WeaponObject* weapon, unsigned int detonated);  // 0x006CCC30
	void OnNetMessage_DetonateWeapon(NetMessage_DetonateWeapon* message);  // 0x006CCCC0
	void OnNetMessage_EndContinualFiring(Racer* racer);  // 0x006CCD90
	void SendNetMessage_WeaponChangeTarget(WeaponObject* weapon, Racer* target);  // 0x006CCDF0
	void OnNetMessage_WeaponChangeTarget(NetMessage_RacerCollision* message);  // 0x006CCE90
	int GetWeaponDefaultDirection(WeaponType weapon, WeaponSurfaceTypes surface, Racer* racer, unsigned int& backwards);  // 0x006CCF40
	const WeaponTargetLocatorSetup* GetAimAssistSetupPtr(WeaponType type, const Racer* owner);  // 0x006CD020
	int GetMainWeaponTypeForAlt(int type);  // 0x006CD0E0
	int GetAltWeaponTypeFromMainType(WeaponType type);  // 0x006CD180
	int IsWeaponFiringBackwards(int type, unsigned int backwards, Racer* racer);  // 0x006CD200
	WeaponObject* CreateWeaponObject(WeaponType type);  // 0x006CD2B0
	void ShieldHit(Racer* racer, int type, const SlSimdMath::SlVector4& point, Racer* attacker);  // 0x006CD300
	void ShieldHitNonWeapon(Racer* racer, const SlSimdMath::SlVector4& point);  // 0x006CD430
	void GetClosestWeaponsTargetedAtPlayer(Racer* racer, WeaponObject** weapons, unsigned int max, unsigned int& count);  // 0x006CD4E0
	int GetActiveWeaponsOfType(int type);  // 0x006CD5B0
	void GetActiveWeaponsFromLaunchGroup(Racer* owner, int launchGroup, WeaponObject** weapons, int maxWeapons, int& numWeapons);  // 0x006CD600
	int GetNumActiveWeapons(unsigned int type);  // 0x006CD680
	WeaponObject* GetActiveWeapon(unsigned int type, Racer* owner);  // 0x006CD6D0
	WeaponObject* FindExistingWeapon(Racer* owner, unsigned int type);  // 0x006CD720
	WeaponObject* GetFirstActiveWeapon(unsigned int& index);  // 0x006CD770
	WeaponObject* GetNextActiveWeapon(unsigned int& index);  // 0x006CD7B0
	void OnNetMessage_EvadeWeapon(NetMessage_EvadeWeapon* message);  // 0x006CD800
	void SendNetMessage_WeaponChangeNavLine(WeaponObject* weapon, Siff::NavData::NavRacingLine* line);  // 0x006CD8A0
	void KillAllWeapons();  // 0x006CD950
	void Reset();  // 0x006CDCB0
	int Launch(WeaponLaunchProperties* launch);  // 0x006CDE20
	void Update(float dt);  // 0x006CE060
	int AttemptExtendWeapon(Racer* owner, unsigned int type);  // 0x006CE2A0
	int DoLaunchWeapon(WeaponLaunchProperties* props);  // 0x006CE300
	void DestroyWeapon(WeaponObject* weapon, Racer* racer);  // 0x006CE4C0
	void WeaponTimeUp(WeaponObject* weapon);  // 0x006CE510
	void PlayWeaponAllocationAnnouncerShout(WeaponType weapon, unsigned int levelUp, unsigned int viewport);  // 0x006CE610
	void OnPostIntegrate(float dt);  // 0x006CE890
	int OnNetMessage_LaunchWeapon(NetMessage_LaunchWeapon* message);  // 0x006CE9E0
	void OnNetMessage_DestroyWeapon(NetMessage_DestroyWeapon* message);  // 0x006CEA90
	~WeaponManager();  // 0x006CEBB0
	static void DestroySetupManager();  // 0x006CECF0
	void Init();  // 0x006CED30
	WeaponManager();  // 0x006CEF00
	void Create(unsigned int restart);  // 0x006CF000

	char m_unknown0[0x4];
	float m_unknown4; // +0x4
	char m_unknown8[0x4];
	float m_unknownC; // +0xC
	float m_unknown10; // +0x10
	WeaponFixedPool<WeaponObject> m_pool; // +0x14
	WeaponPattern m_launchQueue[10]; // +0x20
	int m_unknown7A0; // +0x7A0
	SePtr<SeInstanceNode> m_pEffectsNode; // +0x7A4
	SePtr<SeNodeBase> m_unknown7AC; // +0x7AC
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
	static float m_fArenaRestockTime[3];  // 0x00B69494
	static ShieldManager m_ShieldManager;  // 0x00BCF98C
};

class SlXMLAttribute;

class WeaponSetup_MineGroup : public WeaponSetup
{
public:
	// drops its three curves; the weapon setup base has nothing to do
	virtual ~WeaponSetup_MineGroup() {} // 0x006CDB00

	WeaponSetup_MineGroup();  // 0x007F2470

	void Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags);  // 0x008B2FE0

	WeaponSetup_Mine m_land; // +0x4
	WeaponSetup_Mine m_water; // +0x1DC
	WeaponSetup_Mine m_air; // +0x3B4
};
