#include "Libraries/Race/Source/Inventory.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "WeaponHelpers.h"
#include "WeaponLaunchProperties.h"

#include "WeaponLauncherManager.h"

#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject_RCHomingMissile.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/WeaponSetup_Mine.h"
#include "Libraries/Race/Source/WeaponSetup_RCHomingMissile.h"
#include "Libraries/Race/Source/WeaponSetup_Rocket.h"
#include "Libraries/Race/Source/World.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "WeaponAutoAimSetup.h"
#include <string.h>
#include "WeaponLauncher_NonHomingRocket.h"
#include "WeaponLauncher_WaterIceCannon.h"
#include "WeaponLauncher_AirIceCannon.h"
#include "WeaponLauncher_Flippy.h"
#include "WeaponLauncher_Firework.h"
#include "WeaponLauncher_Pursuit.h"

#include "WeaponLauncher_ArenaRocket.h"
#include "WeaponLauncher_Torpedo.h"
#include "WeaponLauncher_ArenaTorpedo.h"
#include "WeaponLauncher_ArenaNonHomingRocket.h"
#include "WeaponLauncher_Time.h"
#include "WeaponLauncher_Boost.h"
#include "WeaponLauncher_Shield.h"
#include "WeaponLauncher_SuperGlove.h"
#include "WeaponLauncher_Warp.h"
#include <math.h>
#include "SeCore/Common/SePtrBase.h"
#include "WeaponTargetLocator.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "WeaponObject_1stPlaceAttack.h"
#include "Libraries/Race/Source/WeaponLauncher_AllStarBlast.h"

#include "Libraries/Race/Source/WeaponLauncher_Blast.h"
#include "Libraries/Race/Source/WeaponLauncher_MachineGun.h"
#include "WeaponLauncher_Mine.h"
#include "WeaponLauncher_RCHomingMissile.h"
#include "WeaponLauncher_Rocket.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// A weapon launcher is the object a racer's inventory holds for a weapon it can fire: its owner,
// weapon type, reload time, "fire held" state, the recoil timer, the owner's inventory, the launcher
// setup, the target locator (its current target record), the previous owner and how long fire
// has been held.
// Members are read raw. GetWeaponType passes the weapon manager to the (static) type mapping
// function; it is not used.

namespace
{
	const unsigned int kMaxPending = 0x20;
	const int kPoolSize = 0xC9;
}

// The launcher pool (a WeaponFixedPool of 201 launchers) and the launchers waiting to be freed (up to 32; their number is kept
// too). Create takes a free launcher of the weapon's launcher type (the table: launcher type, how many, weapon type), gives it its
// owner and lets it set up; Destroy frees a launcher at once when it is ready (ReadyToDestroy), otherwise it waits on the list
// until Update finds it ready.
// The pool functions are the WeaponFixedPool template's (UseType is shared with the other pools). The static Create is passed the
// manager (the world's weapon manager's launchers); that is written out here.

struct LauncherTypeEntry
{
	int m_launcherType;
	int m_count;
	int m_weaponType;
};

LauncherTypeEntry g_LauncherTypes[25] = {
	{ 0, 8, 21 },
	{ 1, 8, 9 },
	{ 2, 8, 0 },
	{ 3, 8, 2 },
	{ 4, 8, 4 },
	{ 5, 8, 6 },
	{ 6, 8, 11 },
	{ 7, 8, 22 },
	{ 8, 8, 23 },
	{ 9, 8, 24 },
	{ 10, 8, 30 },
	{ 11, 8, 32 },
	{ 12, 8, 3 },
	{ 13, 8, 12 },
	{ 14, 8, 14 },
	{ 15, 8, 16 },
	{ 16, 8, 25 },
	{ 17, 8, 31 },
	{ 18, 8, 36 },
	{ 19, 8, 17 },
	{ 20, 8, 37 },
	{ 21, 8, 38 },
	{ 22, 8, 26 },
	{ 23, 12, 7 },
	{ 24, 5, 39 }
};                                 // 0x00B6BA98 .. 0x00B6BBCC
const int kNumLauncherTypes = sizeof(g_LauncherTypes) / sizeof(g_LauncherTypes[0]);  // the loops end at the table's end

int g_WeaponLauncherBase_NextId;                                             // 0x00BD0C48

void WeaponLauncherManager::UpdateRemoteLauncher(Racer* racer)
{
	if (racer != 0)
	{
		WeaponLauncherBase* const launcher = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY))->GetCurrentWeaponLauncher();
		if (launcher != 0)
		{
			launcher->CheckForRemoteLaunch();
		}
	}
}

void WeaponLauncherBase::OnLaunch(unsigned int)
{
	m_recoilTimer = m_recoilTime;
}

SlSimdMath::SlVector4 WeaponLauncherBase::GetDirection(int)
{
	SlSimdMath::SlVector4 direction;
	if (m_pOwner != 0)
	{
		direction = m_direction;
		return direction;
	}
	direction = g_SlVector4_Zero;
	return direction;
}

void WeaponLauncherBase::Update(float deltaTime)
{
	if (m_initialised == 0)
	{
		const WeaponAutoAimSetup* const setup = RaceHandler::m_pWorld->m_pWeaponManager->GetAimAssistSetupPtr(static_cast<WeaponType>(m_weaponType), m_pOwner);
		if (setup != 0 && setup->m_enabled == 1)
		{
			m_targetLocator.m_pSetup = setup;
			m_hasSetup = 1;
		}
		m_initialised = 1;
	}

	if (m_recoilTimer > 0.0f && IsAbleToReload() != 0)
	{
		m_recoilTimer -= deltaTime;
		if (m_recoilTimer <= 0.0f)
		{
			m_recoilTimer = 0.0f;
			OnReload();
		}
	}

	if (m_fireHeld != 0)
	{
		m_heldTime += deltaTime;
		return;
	}
	m_heldTime = 0.0f;
}

int WeaponLauncherBase::IsRecoiling()
{
	return m_pOwner != 0 && m_recoilTimer > 0.0f;
}

void WeaponLauncherBase::OnUpdateInventory(int shots)
{
	const Racer* const owner = m_pOwner;
	if (owner != 0)
	{
		Inventory* const inventory = static_cast<Inventory*>(owner->m_services.GetService(ServiceHash_INVENTORY));
		if (inventory != 0)
		{
			inventory->WeaponUsed(shots);
		}
	}
}

// PredictLinearVelocity: the velocity to launch at (from a position, at a speed) so that a
// projectile meets a target moving at a constant velocity: the earliest positive time t of
// |d + v t| = speed t (d the offset to the target, v its velocity) gives d / t + v; 0 when the
// target cannot be reached.
// OnCreate clears the launcher (reload scale 1, no owner, no target node, the target
// locator reset) and gives it the next launcher id.
int WeaponLauncherBase::PredictLinearVelocity(const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& target,
	const SlSimdMath::SlVector4& targetVelocity, float speed, SlSimdMath::SlVector4& velocity)
{
	const SlSimdMath::SlVector4& v = targetVelocity;
	SlSimdMath::SlVector4 d;
	(SlSimdMath::SlVec(target) - SlSimdMath::SlVec(from)).Store(d);
	const float a = SlSimdMath::LengthSq3(SlSimdMath::SlVec(v)).X() - speed * speed;
	float b = SlSimdMath::Dot3(SlSimdMath::SlVec(v), SlSimdMath::SlVec(d)).X();
	b = b + b;
	const float discriminant = b * b - a * 4.0f * SlSimdMath::LengthSq3(SlSimdMath::SlVec(d)).X();
	if (discriminant < 0.0f)
	{
		return 0;
	}
	const float root = sqrtf(discriminant);
	const float first = (root - b) / (a + a);
	const float second = (-b - root) / (a + a);
	float time = 0.0f;
	bool found = false;
	if (first > 0.0f)
	{
		time = first;
		found = true;
	}
	if (second > 0.0f && (!found || time > second))
	{
		time = second;
	}
	else if (!found)
	{
		return 0;
	}
	SlSimdMath::SlVector4& out = velocity;
	out[0] = d[0] / time + v[0];
	out[1] = d[1] / time + v[1];
	out[2] = d[2] / time + v[2];
	return 1;
}

unsigned int WeaponLauncherBase::GetWeaponType(unsigned int alternate) const
{
	if (alternate != 0)
	{
		return static_cast<unsigned int>(
			RaceHandler::m_pWorld->m_pWeaponManager->GetAltWeaponTypeFromMainType(static_cast<WeaponType>(static_cast<int>(m_weaponType))));
	}
	return m_weaponType;
}

// the all star move's launcher fires by starting the owner's all star move (Racer::StartAllStarPower, which only sends the start message)
void WeaponLauncher_AllStarMove::CheckForLaunch(unsigned int fire, unsigned int, unsigned int, unsigned int)
{
	if (fire == 0)
	{
		return;
	}
	Racer* const owner = m_pOwner;
	if (owner != 0)
	{
		owner->SendNetMessage_StartAllStar();
	}
}

// every launcher destroyed (its deleting destructor) and its item emptied
void WeaponLauncherManager::DestroyAll()
{
	for (int i = 0; i < m_pool.m_poolCount; ++i)
	{
		if (m_pool.m_pSlots[i].m_pObject != 0)
		{
			delete m_pool.m_pSlots[i].m_pObject;
		}
		m_pool.m_pSlots[i].m_pObject = 0;
		m_pool.m_pSlots[i].m_inUse = 0;
	}
}

WeaponLauncherManager::~WeaponLauncherManager()
{
	DestroyAll();
	memset(m_pending, 0, sizeof(m_pending));
	m_numPending = 0;
}

// which way the racer's launcher of a weapon type fires (its GetDirection); without one the
// racer body's forward axis, with no racer straight up
SlSimdMath::SlVector4 WeaponLauncherManager::GetLauncherDirection(int weaponType, Racer* racer, int index)
{
	unsigned int slot = 0;
	FixedPoolObjectBase<WeaponLauncherBase>* object = 0;
	while (m_pool.GetNextInUseObject(&slot, &object))
	{
		WeaponLauncherBase* const launcher = static_cast<WeaponLauncherBase*>(object);
		if (launcher != 0 && static_cast<int>(launcher->m_weaponType) == weaponType && launcher->m_pOwner == racer)
		{
			return launcher->GetDirection(index);
		}
	}
	if (racer != 0)
	{
		return racer->GetPhysicsBody()->m_shapeTransform.row[2];
	}
	return SlSimdMath::SlVec(g_SlVector4_YAxis);
}

// the launch properties go to every launcher of their weapon type (the main type of an alternate
// weapon) and owner (UpdateMultiShot)
void WeaponLauncherManager::UpdateMultiShot(WeaponLaunchProperties* properties)
{
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponLauncherBase>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponLauncherBase* const launcher = static_cast<WeaponLauncherBase*>(object);
		if (launcher == 0)
		{
			continue;
		}
		const int type = properties->m_alternate == 0
			? static_cast<int>(launcher->m_weaponType)
			: RaceHandler::m_pWorld->m_pWeaponManager->GetAltWeaponTypeFromMainType(static_cast<WeaponType>(static_cast<int>(launcher->m_weaponType)));
		if (type == properties->m_type && launcher->m_pOwner == properties->m_pRacer)
		{
			launcher->UpdateMultiShot(*properties);
		}
	}
}

void WeaponLauncherManager::UpdateLauncher(Racer* racer, unsigned int fire, unsigned int fireAlt, unsigned int released,
	unsigned int backwards, unsigned int forwards)
{
	if (racer == 0)
	{
		return;
	}
	Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory == 0)
	{
		return;
	}
	WeaponLauncherBase* const launcher = inventory->GetCurrentWeaponLauncher();
	if (launcher == 0)
	{
		return;
	}

	// which of the two direction inputs fires the weapon the other way round
	unsigned int defaultForwards = 1;
	WeaponManager* const weapons = RaceHandler::m_pWorld->m_pWeaponManager;
	const int surface = WeaponHelpers::GetSurfaceTypeFromDriveMode(launcher->m_pOwner);
	const int known = weapons->GetWeaponDefaultDirection(static_cast<WeaponType>(static_cast<int>(launcher->m_weaponType)),
		static_cast<WeaponSurfaceTypes>(surface), launcher->m_pOwner, defaultForwards);
	unsigned int reversed = forwards;
	unsigned int other = backwards;
	if (known == 0)
	{
		reversed = 0;
		other = 0;
	}
	if (defaultForwards == 0)
	{
		reversed = other;
	}
	launcher->CheckForLaunch(fire, fireAlt, released, reversed);
}

void WeaponLauncherManager::UpdateInventory(WeaponLaunchProperties* properties)
{
	if (properties == 0 || properties->m_pRacer == 0)
	{
		return;
	}
	Inventory* const inventory = static_cast<Inventory*>(properties->m_pRacer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory == 0)
	{
		return;
	}

	// the launcher of the fired weapon counts the shots
	WeaponLauncherBase* const launcher = inventory->GetCurrentWeaponLauncher();
	if (launcher != 0 &&
		static_cast<int>(launcher->m_weaponType) == RaceHandler::m_pWorld->m_pWeaponManager->GetMainWeaponTypeForAlt(properties->m_type))
	{
		launcher->OnUpdateInventory(properties->m_shots);
	}
	inventory->ClearEmptySlot();
}

void WeaponLauncherBase::UpdateDirection()
{
	using namespace SlSimdMath;
	Racer* const racer = m_pOwner;
	if (racer == 0)
	{
		return;
	}
	SlVector4& direction = m_direction;
	const WeaponTarget* const aim = m_targetLocator.m_pBestTarget;
	Racer* const target = (m_hasSetup != 0 && aim != 0) ? aim->m_pRacer : 0;
	if (target != 0)
	{
		const SlVector4 to = target->GetPhysPosition();
		(SlSimdMath::SlVec(to) - GetPosition(::weapon_locator_position_Front)).Store(direction);
	}
	else
	{
		const SlVector4 length = SlVec(_mm_set_ss(500.0f));
		(SplatX(SlSimdMath::SlVec(length)) * racer->GetPhysicsBody()->m_shapeTransform.row[2]).Store(direction);
	}
	Normalise3(SlVec(direction)).Store(direction);
}

// The locator aims from where the launcher's first position is, relative to the racer (nothing when that
// position is the origin); then it looks for targets over the frame's time.

void WeaponLauncherBase::UpdateAutoAim()
{
	using namespace SlSimdMath;
	if (m_hasSetup == 0 || m_pOwner == 0)
	{
		return;
	}
	const SlVector4 position = m_pOwner->GetPhysPosition();
	SlVec offset = SlVec(g_SlVector4_Zero);
	const SlVector4 launch = GetPosition(::weapon_locator_position_Front);
	if (AllLess(SlVec::Zero(), SplatX(Sqrt(LengthSq3(SlVec(launch))))))
	{
		offset = SlSimdMath::SlVec(GetPosition(::weapon_locator_position_Front)) - SlSimdMath::SlVec(position);   // the returned value read in place (0x006F96C7)
	}
	offset.Store(m_targetLocator.m_muzzleOffset);
	m_targetLocator.UpdateTargetLocator(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
}

int WeaponLauncherBase::GetTargetID()
{
	// the racer's targetting service first, then this launcher's own locator
	const TargetingSystem* const targetting = static_cast<TargetingSystem*>(m_pOwner->m_services.GetService(ServiceHash_TARGETING));
	if (targetting != 0 && targetting->m_targetingAllowed != 0 && targetting->m_pTargetRacer != 0)
	{
		return targetting->m_pTargetRacer->m_index;
	}
	if (m_hasSetup != 0 && m_targetLocator.m_pBestTarget != 0)
	{
		const Racer* const target = m_targetLocator.m_pBestTarget->m_pRacer;
		if (target != 0)
		{
			return target->m_index;
		}
	}
	return -1;
}

WeaponLauncherManager::WeaponLauncherManager() : m_pool(kPoolSize)
{
	memset(m_pending, 0, sizeof(m_pending));
	m_numPending = 0;
}

// every launcher in use freed (25 passes), the waiting list emptied
void WeaponLauncherManager::Reset()
{
	for (int pass = 0x19; pass != 0; --pass)
	{
		unsigned int index = 0;
		FixedPoolObjectBase<WeaponLauncherBase>* object = 0;
		while (m_pool.GetNextInUseObject(&index, &object))
		{
			WeaponLauncherBase* const launcher = static_cast<WeaponLauncherBase*>(object);
			if (launcher != 0)
			{
				m_pool.Free(launcher, 0);
			}
		}
	}
	memset(m_pending, 0, sizeof(m_pending));
	m_numPending = 0;
}

WeaponLauncherBase* WeaponLauncherManager::Create(int weaponType, Racer* owner)
{
	int launcherType = -1;
	for (int i = 0; i < kNumLauncherTypes; ++i)
	{
		if (g_LauncherTypes[i].m_weaponType == weaponType)
		{
			launcherType = g_LauncherTypes[i].m_launcherType;
			break;
		}
	}
	WeaponLauncherBase* const launcher = m_pool.UseType(launcherType);
	if (launcher == 0)
	{
		return 0;
	}
	launcher->SetOwner(owner);
	launcher->OnAllocate();
	return launcher;
}

void WeaponLauncherManager::Destroy(WeaponLauncherBase* launcher)
{
	if (launcher == 0)
	{
		return;
	}
	if (launcher->ReadyToDestroy() == 0 && m_numPending < kMaxPending)
	{
		for (unsigned int i = 0; i < kMaxPending; ++i)
		{
			if (m_pending[i] == 0)
			{
				m_pending[i] = launcher;
				++m_numPending;
				return;
			}
		}
		return;
	}
	m_pool.Free(launcher, 0);
}

void WeaponLauncherManager::Update(float dt)
{
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponLauncherBase>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponLauncherBase* const launcher = static_cast<WeaponLauncherBase*>(object);
		if (launcher != 0)
		{
			launcher->Update(dt);
		}
	}
	for (unsigned int i = 0; i < m_numPending; ++i)
	{
		if (m_pending[i] != 0 && m_pending[i]->ReadyToDestroy() != 0)
		{
			m_pool.Free(m_pending[i], 0);
			m_pending[i] = 0;
			--m_numPending;
		}
	}
}

void WeaponLauncherBase::OnCreate()
{
	m_recoilTime = 1.0f;
	m_pOwner = 0;
	m_targetNode = static_cast<SeNodeBase*>(0);
	m_fireHeld = 0;
	m_recoilTimer = 0.0f;
	m_launchCount = 0;
	m_ammoUsed = 0;
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(m_direction);
	m_fireHeldAlt = 0;
	m_targetLocator.Reset();
	m_pPreviousOwner = 0;
	m_heldTime = 0.0f;
	++g_WeaponLauncherBase_NextId;
	m_pendingLaunch = 0;
	m_launcherId = g_WeaponLauncherBase_NextId;
}

void WeaponLauncherBase::SetPreviousOwner(Racer* racer)
{
	m_pPreviousOwner = racer;
}

void WeaponLauncherBase::SetFireHeld(unsigned int held, unsigned int heldAlt)
{
	m_fireHeld = held;
	m_fireHeldAlt = heldAlt;
	m_targetLocator.m_fireHeld = held;
}

Racer* WeaponLauncherBase::GetTargetedRacer()
{
	const WeaponTarget* const target = m_targetLocator.m_pBestTarget;
	if (target != 0)
	{
		return target->m_pRacer;
	}
	return 0;
}

// The launchers' constructors (each sets its weapon type after its base's constructor; the launchers derived straight
// from WeaponLauncherBase have no base constructor of their own).

WeaponLauncher_NonHomingRocket::WeaponLauncher_NonHomingRocket()
{
	m_weaponType = ::kWPN_NON_HOMING_ROCKET;
}

WeaponLauncher_WaterIceCannon::WeaponLauncher_WaterIceCannon()
{
	m_weaponType = ::kWPN_WATER_ICE_CANNON;
}

WeaponLauncher_AirIceCannon::WeaponLauncher_AirIceCannon()
{
	m_weaponType = ::kWPN_AIR_ICE_CANNON;
}

WeaponLauncher_Flippy::WeaponLauncher_Flippy()
{
	m_weaponType = ::kWPN_FLIPPY;
}

WeaponLauncher_Firework::WeaponLauncher_Firework()
{
	m_weaponType = ::kWPN_FIREWORK;
}

WeaponLauncher_Pursuit::WeaponLauncher_Pursuit()
{
	m_weaponType = ::kWPN_PURSUIT;
}

// The members construct themselves (the target locator, the sixteen locator node pointers, the target
// node); defined here, between the launchers that call it and the ones below.
WeaponLauncherBase::WeaponLauncherBase()
{
	m_weaponType = 0xFFFFFFFF;
	m_initialised = 0;
	m_hasSetup = 0;
}

// GetCurrentLaunchLocator: the launch locator node for that position (up to 4) on the racer's current vehicle model (up to 3):
// node references (0x20 bytes per position and 8 per model); none otherwise.
SePtr<SeInstanceNode> WeaponLauncherBase::GetCurrentLaunchLocator(::weapon_locator_positions position)
{
	Racer* const racer = m_pOwner;
	if (racer != 0 && static_cast<int>(position) < 4)
	{
		const int model = racer->GetVehicleModelType();
		if (model <= 0x2)
		{
			SeInstanceNode* const locator =
				m_locators[static_cast<int>(position) * 4 + model].Get();
			if (locator != 0)
			{
				const SePtr<SeInstanceNode> held(locator);
				return held;
			}
		}
	}
	return SePtr<SeInstanceNode>();
}

// Where the launch locator is in the frame of the racer's vehicle (zero with no locator).

SlSimdMath::SlVector4 WeaponLauncherBase::GetLaunchOffset(::weapon_locator_positions position)
{
	SlSimdMath::SlVector4 offset = SlSimdMath::SlVec(g_SlVector4_Zero);
	if (m_pOwner != 0)
	{
		const SePtr<SeInstanceNode> locator(GetCurrentLaunchLocator(position).Get());
		if (locator.Get() != 0)
		{
			const SlSimdMath::SlVec point(static_cast<const SeInstanceTransformNode*>(locator.Get())->m_world.row[3]);
			const SlSimdMath::SlMat vehicle(m_pOwner->GetEntity(::eVehicleType_Current)->m_world);
			offset = SlSimdMath::SetW(SlSimdMath::TransformNormal(point - vehicle.r[3], SlSimdMath::Transpose(vehicle)), point);
		}
	}
	return offset;
}

// The launcher's input each frame (pressed, held, released, and whether the alternate fire is
// meant): the fire held state is passed on. A press (with no launch pending), a hold or a release
// may launch: a weapon that fires several shots at once launches on a release or a long enough
// hold, otherwise on the press; the launch is held back while the derived launcher has one
// pending. The launch properties name the weapon (its alternate type for the alternate fire), the
// owner, the target, the surface, the position and the offset from the launch locator (backwards
// for weapons that fire behind), the owner's override direction, the launcher and the shots (those
// in the current slot after a long hold, within the weapon's limits). While held, racer flag
// 0x20000 says whether the weapon needs a debounce.

void WeaponLauncherBase::CheckForLaunch(unsigned int pressed, unsigned int held, unsigned int released, unsigned int alternate)
{
	WeaponManager* const weapons = RaceHandler::m_pWorld->m_pWeaponManager;
	SetFireHeld(pressed != 0 || held != 0 || released != 0, alternate);
	int minShots = 1;
	int maxShots = 1;
	unsigned int launch = 0;
	if ((m_pendingLaunch == 0 && pressed != 0) || held != 0 || released != 0)
	{
		minShots = WeaponManager::GetMinConcurrentShotsForWeapon(static_cast<WeaponType>(alternate != 0 ? RaceHandler::m_pWorld->m_pWeaponManager->GetAltWeaponTypeFromMainType(static_cast<WeaponType>(m_weaponType)) : static_cast<int>(m_weaponType)), m_pOwner);
		maxShots = WeaponManager::GetMaxConcurrentShotsForWeapon(static_cast<WeaponType>(alternate != 0 ? RaceHandler::m_pWorld->m_pWeaponManager->GetAltWeaponTypeFromMainType(static_cast<WeaponType>(m_weaponType)) : static_cast<int>(m_weaponType)), m_pOwner);
		if (OnDerivedWantsLaunch() != 0)
		{
			pressed = 1;
		}
		else if (maxShots > minShots)
		{
			pressed = released != 0 || m_heldTime >= WeaponManager::m_fPushAndHoldTriggerTime;
		}
		if (pressed != 0)
		{
			m_pendingLaunch = OnLaunchRequested();
			launch = pressed;
		}
	}
	if (m_pendingLaunch != 0)
	{
		const int pending = OnUpdatePendingLaunch();
		launch = pending == 0;
		m_pendingLaunch = pending;
	}
	if (launch == 0)
	{
		return;
	}
	int shots = 1;
	if (m_heldTime >= WeaponManager::m_fPushAndHoldTriggerTime)
	{
		Inventory* const inventory = static_cast<Inventory*>(m_pOwner->m_services.GetService(ServiceHash_INVENTORY));
		shots = inventory->GetNumShotsInSlot(inventory->m_selectedSlot[inventory->m_context]);
	}
	if (shots < minShots)
	{
		shots = minShots;
	}
	else if (shots > maxShots)
	{
		shots = maxShots;
	}
	WeaponLaunchProperties properties;
	properties.m_type = static_cast<WeaponType>(m_weaponType);
	properties.m_pRacer = m_pOwner;
	properties.m_alternate = m_fireHeldAlt;
	properties.m_flags = 1;
	properties.m_pOther = m_pPreviousOwner;
	properties.m_shots = shots;
	properties.m_launchGroup = m_launcherId;
	properties.m_ignoreMask = m_pOwner != 0 ? m_pOwner->m_launchSetting : 0;
	const unsigned int backwards = weapons->IsWeaponFiringBackwards(properties.m_type, properties.m_alternate, properties.m_pRacer) != 0;
	properties.m_position = GetPosition(static_cast<::weapon_locator_positions>(backwards));
	properties.m_vectorA = GetLaunchOffset(static_cast<::weapon_locator_positions>(backwards));
	UpdateAutoAim();
	UpdateDirection();
	properties.m_targetIndex = GetTargetID();
	if (m_pOwner != 0)
	{
		SlSimdMath::SlVector4 direction;
		if (m_pOwner->GetOverrideWeaponLaunchDirection(direction) != 0)
		{
			properties.m_flags |= 8;
			properties.m_direction = direction;
		}
		properties.m_surface = WeaponHelpers::GetSurfaceTypeFromDriveMode(m_pOwner);
	}
	if (properties.m_alternate != 0)
	{
		properties.m_type = static_cast<WeaponType>(weapons->GetAltWeaponTypeFromMainType(properties.m_type));
	}
	weapons->Launch(&properties);
	if (held != 0)
	{
		const int debounce = OnWeaponNeedsDebounce();
		Racer* const owner = m_pOwner;
		owner->m_weaponDebounce = debounce;
	}
}

// WeaponLauncher_1stPlaceAttack::CheckForLaunch: with the launch argument the fire is held
// and on a press the attack launches from the racer on its surface (when 1 or 2) with the launcher's
// variant; otherwise the base's check.

void WeaponLauncher_1stPlaceAttack::CheckForLaunch(unsigned int pressed, unsigned int held, unsigned int released, unsigned int launch)
{
	if (launch == 0)
	{
		WeaponLauncherBase::CheckForLaunch(pressed, held, released, 0);
		return;
	}
	SetFireHeld(pressed != 0 || held != 0, launch);
	if (pressed == 0)
	{
		return;
	}
	Racer* const racer = m_pOwner;
	int surface = 0;
	if (racer != 0)
	{
		const int type = racer->m_driveMode;
		if (type == ::eDriveMode_Plane)
		{
			surface = type;
		}
		else if (type == ::eDriveMode_Boat)
		{
			surface = type;
		}
	}
	const unsigned int variant = static_cast<unsigned int>(m_launcherId);
	WeaponObject_1stPlaceAttack::Launch(m_pOwner, 0, racer->GetPhysPosition(), variant, 1,
		static_cast<WeaponSurfaceTypes>(surface));
}

WeaponLauncher_1stPlaceAttack::WeaponLauncher_1stPlaceAttack()
{
	m_weaponType = ::kWPN_1ST_PLACE_ATTACK_PROJECTILE;
}

WeaponLauncher_ArenaRocket::WeaponLauncher_ArenaRocket()
{
	m_weaponType = ::kWPN_ARENA_ROCKET;
}

WeaponLauncher_Torpedo::WeaponLauncher_Torpedo()
{
	m_weaponType = ::kWPN_TORPEDO;
}

WeaponLauncher_ArenaTorpedo::WeaponLauncher_ArenaTorpedo()
{
	m_weaponType = ::kWPN_ARENA_TORPEDO;
}

WeaponLauncher_ArenaNonHomingRocket::WeaponLauncher_ArenaNonHomingRocket()
{
	m_weaponType = ::kWPN_ARENA_NON_HOMING_ROCKET;
}

WeaponLauncher_Time::WeaponLauncher_Time()
{
	m_weaponType = ::kWPN_TIME;
}

WeaponLauncher_Boost::WeaponLauncher_Boost()
{
	m_weaponType = ::kWPN_BOOST;
}

WeaponLauncher_Shield::WeaponLauncher_Shield()
{
	m_weaponType = ::kWPN_SHIELD;
}

WeaponLauncher_SuperGlove::WeaponLauncher_SuperGlove()
{
	m_weaponType = ::kWPN_SUPER_GLOVE;
}

WeaponLauncher_Warp::WeaponLauncher_Warp()
{
	m_weaponType = ::kWPN_WARP;
}

WeaponLauncher_AllStarMove::WeaponLauncher_AllStarMove()
{
	m_weaponType = ::kWPN_ALLSTAR;
}

// A new launcher of the type, once set up. The types are only known by what they make here.

WeaponLauncherBase* WeaponLauncherManager::CreateLauncherType(LauncherTypes type)
{
	WeaponLauncherBase* launcher = 0;
	switch (type)
	{
	case ::kLauncher_AllStarMove:
		launcher = new (0x10u) WeaponLauncher_AllStarMove();
		break;
	case ::kLauncher_NonHomingRocket:
		launcher = new (0x10u) WeaponLauncher_NonHomingRocket();
		break;
	case ::kLauncher_Rocket:
		launcher = new (0x10u) WeaponLauncher_Rocket();
		break;
	case ::kLauncher_ArenaRocket:
		launcher = new (0x10u) WeaponLauncher_ArenaRocket();
		break;
	case ::kLauncher_Torpedo:
		launcher = new (0x10u) WeaponLauncher_Torpedo();
		break;
	case ::kLauncher_ArenaTorpedo:
		launcher = new (0x10u) WeaponLauncher_ArenaTorpedo();
		break;
	case ::kLauncher_ArenaNonHomingRocket:
		launcher = new (0x10u) WeaponLauncher_ArenaNonHomingRocket();
		break;
	case ::kLauncher_AllStarRocket:
		launcher = new (0x10u) WeaponLauncher_AllStarRocket();
		break;
	case ::kLauncher_AllStarMine:
		launcher = new (0x10u) WeaponLauncher_AllStarMine();
		break;
	case ::kLauncher_AllStarBlast:
		launcher = new (0x10u) WeaponLauncher_AllStarBlast();
		break;
	case ::kLauncher_Boost:
		launcher = new (0x10u) WeaponLauncher_Boost();
		break;
	case ::kLauncher_Shield:
		launcher = new (0x10u) WeaponLauncher_Shield();
		break;
	case ::kLauncher_Mine:
		launcher = new (0x10u) WeaponLauncher_Mine();
		break;
	case ::kLauncher_Blast:
		launcher = new (0x10u) WeaponLauncher_Blast();
		break;
	case ::kLauncher_Warp:
		launcher = new (0x10u) WeaponLauncher_Warp();
		break;
	case ::kLauncher_1stPlaceAttack:
		launcher = new (0x10u) WeaponLauncher_1stPlaceAttack();
		break;
	case ::kLauncher_AirIceCannon:
		launcher = new (0x10u) WeaponLauncher_AirIceCannon();
		break;
	case ::kLauncher_WaterIceCannon:
		launcher = new (0x10u) WeaponLauncher_WaterIceCannon();
		break;
	case ::kLauncher_RCHomingMissile:
		launcher = new (0x10u) WeaponLauncher_RCHomingMissile();
		break;
	case ::kLauncher_Flippy:
		launcher = new (0x10u) WeaponLauncher_Flippy();
		break;
	case ::kLauncher_Time:
		launcher = new (0x10u) WeaponLauncher_Time();
		break;
	case ::kLauncher_SuperGlove:
		launcher = new (0x10u) WeaponLauncher_SuperGlove();
		break;
	case ::kLauncher_Firework:
		launcher = new (0x10u) WeaponLauncher_Firework();
		break;
	case ::kLauncher_MachineGun:
		launcher = new (0x10u) WeaponLauncher_MachineGun();
		break;
	case ::kLauncher_Pursuit:
		launcher = new (0x10u) WeaponLauncher_Pursuit();
		break;
	default:
		return 0;
	}
	if (launcher != 0)
	{
		launcher->OnCreate();
	}
	return launcher;
}

SlSimdMath::SlVector4 WeaponLauncherBase::GetPosition(::weapon_locator_positions position)
{
	if (m_pOwner != 0)
	{
		if (m_pOwner->m_isAlternateVersion != 0)
		{
			return m_pOwner->GetPhysPosition();
		}
		const SePtr<SeInstanceNode> locator(GetCurrentLaunchLocator(position).Get());
		if (locator.Get() != 0)
		{
			return static_cast<const SeInstanceTransformNode*>(locator.Get())->m_world.row[3];
		}
		return m_pOwner->GetPhysicsBody()->m_shapeTransform.row[3];
	}
	return g_SlVector4_Zero;
}

// A fire point of a racer's vehicle: the named locator under the vehicle's entity, if it is a transform
// node. The launcher keeps all four fire points of each of the three vehicles.

SePtr<SeInstanceTransformNode > WeaponLauncherBase::GetLocator(Racer* racer, ::weapon_locator_positions position, ::eVehicleTypes vehicle)
{
	if (racer == 0)
	{
		return SePtr<SeInstanceTransformNode >();
	}
	SePtr<SeInstanceTransformNode > locator;
	const SePtr<SeInstanceTransformNode > entity(racer->GetEntity(vehicle));
	if (entity.Get() == 0)
	{
		return SePtr<SeInstanceTransformNode >();
	}
	SePtr<SeGraphNode > node;
	switch (position)
	{
	case ::weapon_locator_position_Front:
		node = SePtr<SeGraphNode >(entity->FindNodeByName("se_locator_firepointfront").Get());
		break;
	case ::weapon_locator_position_Rear:
		node = SePtr<SeGraphNode >(entity->FindNodeByName("se_locator_firepointrear").Get());
		break;
	case ::weapon_locator_position_Left:
		node = SePtr<SeGraphNode >(entity->FindNodeByName("se_locator_firepointleft").Get());
		break;
	case ::weapon_locator_position_Right:
		node = SePtr<SeGraphNode >(entity->FindNodeByName("se_locator_firepointright").Get());
		break;
	default:
		break;
	}
	if (node.Get() != 0 && node->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
	{
		locator = SePtr<SeInstanceTransformNode >(static_cast<SeInstanceTransformNode*>(node.Get()));
		return locator;
	}
	return SePtr<SeInstanceTransformNode >();
}

// The pool's slots get the number of launchers of each type the table asks for; none is pending.
void WeaponLauncherManager::CreateLaunchers()
{
	for (int i = 0; i < kNumLauncherTypes; ++i)
	{
		const LauncherTypeEntry& entry = g_LauncherTypes[i];
		for (int made = 0; made < entry.m_count; ++made)
		{
			WeaponLauncherBase* const launcher = CreateLauncherType(static_cast<LauncherTypes>(entry.m_launcherType));
			const int launcherType = entry.m_launcherType;
			for (int slot = 0; slot < m_pool.m_poolCount; ++slot)
			{
				if (m_pool.m_pSlots[slot].m_pObject == 0)
				{
					m_pool.m_pSlots[slot].m_pObject = launcher;
					m_pool.m_pSlots[slot].m_type = launcherType;
					break;
				}
			}
		}
	}
	memset(m_pending, 0, sizeof(m_pending));
	m_numPending = 0;
}

void WeaponLauncherBase::SetupWeaponLocators(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	for (int vehicle = 0; vehicle <= 2; ++vehicle)
	{
		for (int position = 0; position < 4; ++position)
		{
			m_locators[position * 4 + vehicle] = GetLocator(racer, static_cast<::weapon_locator_positions>(position), static_cast<::eVehicleTypes>(vehicle)).Get();
		}
	}
}

void WeaponLauncherBase::SetOwner(Racer* racer)
{
	m_pOwner = racer;
	if (racer != 0)
	{
		m_targetLocator.m_pRacer = racer;
		SetupWeaponLocators(racer);
		m_pInventory = static_cast<Inventory*>(m_pOwner->m_services.GetService(ServiceHash_INVENTORY));
	}
}
