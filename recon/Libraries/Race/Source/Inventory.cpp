#include "Inventory.h"
#include "Libraries/Race/Source/RacingGame/Message.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "ServiceList.h"
#include "WeaponIconService.h"

#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "WeaponManager.h"
#include "World.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "SlPhysics/Common/Shared/SlRcListener.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the weapon one context turns into in another: [weapon * 4 + context], -1 for none
int g_Inventory_ContextWeaponMap[201] = {
	0, 0, 4, 0, -1, -1, -1, 0,
	2, 2, 6, 0, 3, 3, 3, 0,
	0, 0, 4, 0, -1, -1, -1, 0,
	2, 2, 6, 0, -1, 7, -1, 0,
	-1, 8, -1, 0, 9, 14, 12, 0,
	-1, -1, -1, 0, 11, 11, 11, 0,
	9, 14, 12, 0, -1, -1, -1, 0,
	9, 14, 9, 0, -1, -1, -1, 0,
	16, 16, 16, 0, 17, 17, 17, 0,
	-1, -1, -1, 0, -1, -1, -1, 0,
	-1, -1, -1, 0, 21, 21, 21, 0,
	22, 22, 22, 0, 23, 23, 23, 0,
	24, 24, 24, 0, 25, 25, 25, 0,
	26, 26, 26, 0, -1, -1, 27, 0,
	28, 28, 28, 0, 29, 29, 29, 0,
	30, 30, 30, 0, 31, 31, 31, 0,
	32, 32, 32, 0, -1, 33, -1, 0,
	-1, -1, -1, 0, -1, -1, -1, 0,
	36, 36, 36, 0, 37, 37, 37, 0,
	38, 38, 38, 0, 39, 39, 39, 0,
	4, -1, 4, 7, 4, -1, 4, -1,
	-1, 0, -1, 0, 0, -1, 0, -1,
	15, 12, 12, -1, -1, 14, 3, 2,
	5, 5, 10, -1, -1, -1, 6, 6,
	8, 1, -1, -1, 4, 9, 11, 13,
	11235400
};          // 0x00A03198

// the weapon racers in co-op pass between them (empty to start)
InventorySlot Inventory::m_sSharedSlot;           // 0x00B692D4

namespace
{
	const int kContextCount = 4;
	const int kSlotsPerContext = 5;
	const int kSharedContext = 3;
	const int kWeaponNone = -1;

	const unsigned int kHudMessage_WeaponParams = 2;
	const int kScoringMessage_Shared = -0x7BC89635;
}

void Inventory::Reset()
{
	for (int context = 0; context < kContextCount; ++context)
	{
		for (int index = 0; index < kSlotsPerContext; ++index)
		{
			InventorySlot& slot = m_slots[context][index];
			slot.m_weapon = kWeaponNone;
			slot.m_shots = 0;
			slot.m_pLauncher = 0;
			slot.m_autoStocked = 0;
		}
		m_totalSlots[context] = 1;
		m_selectedSlot[context] = 0;
		m_infiniteAmmo[context] = 0;
	}

	m_initialised = false;
	m_reloadTimer = 0.0f;
	m_unknown188 = 0;
	m_context = 0;
	m_hudEnabled = 1;

	m_sSharedSlot.m_weapon = kWeaponNone;
	m_sSharedSlot.m_shots = 0;
	m_sSharedSlot.m_pLauncher = 0;
	m_sSharedSlot.m_autoStocked = 0;
	m_lastRemoved = kWeaponNone;
}

void Inventory::SetNumShots(int slotIndex, WeaponType type, int amount)
{
	// the slot count table is indexed by the slot number, not by the context.
	if (slotIndex < m_totalSlots[slotIndex])
	{
		if (static_cast<int>(type) == ::kWPN_PURSUIT)
		{
			const unsigned int limit = WeaponManager::GetDefaultShotsForWeapon(type, m_pOwner);
			m_slots[m_context][slotIndex].m_shots += amount;
			if (m_slots[m_context][slotIndex].m_shots > limit)
			{
				m_slots[m_context][slotIndex].m_shots = limit;
			}
		}
		else
		{
			m_slots[m_context][slotIndex].m_shots = amount;
		}
	}
}

// The racer holds the weapon when the current context has it as its weapon type (the contexts are 0x50 bytes each).
bool Inventory::IsHoldingWeapon(int weapon)
{
	if (m_slots[m_context][0].m_weapon == weapon)
	{
		return true;
	}
	return false;
}

void Inventory::SetServiceObject(void* object)
{
	m_pOwner = static_cast<Racer*>(object);
}

void Inventory::OnTransform(::inventory_context from, ::inventory_context to)
{
	const int fromContext = static_cast<int>(from);
	const int toContext = static_cast<int>(to);

	if (fromContext == toContext || fromContext >= kSharedContext || toContext >= kSharedContext)
	{
		return;
	}

	WeaponLauncherManager& launchers = RaceHandler::m_pWorld->m_pWeaponManager->m_launchers;
	for (int index = 0; index < m_totalSlots[fromContext]; ++index)
	{
		InventorySlot& source = m_slots[fromContext][index];
		const int weapon = source.m_weapon;
		if (weapon == kWeaponNone || weapon >= ::kWPN_MAX_TYPES)
		{
			continue;
		}

		const int mapped = g_Inventory_ContextWeaponMap[weapon * kContextCount + toContext];
		if (mapped == kWeaponNone)
		{
			continue;
		}

		if (mapped == weapon)
		{
			m_slots[toContext][index].m_pLauncher = source.m_pLauncher;
			m_slots[toContext][index].m_weapon = source.m_weapon;
			m_slots[toContext][index].m_shots = source.m_shots;
			m_slots[toContext][index].m_autoStocked = m_slots[fromContext][index].m_autoStocked;
			source.m_pLauncher = 0;
			source.m_shots = 0;
			m_slots[fromContext][index].m_autoStocked = 0;
		}
		else
		{
			WeaponLauncherBase* const launcher = launchers.Create(mapped, m_pOwner);
			if (launcher != 0)
			{
				m_slots[toContext][index].m_weapon = mapped;
				m_slots[toContext][index].m_pLauncher = launcher;
				m_slots[toContext][index].m_shots = source.m_shots;
				m_slots[toContext][index].m_autoStocked = m_slots[fromContext][index].m_autoStocked;

				launcher->SetAmmo(source.m_shots);
			}
			launchers.Destroy(source.m_pLauncher);
			source.m_pLauncher = 0;
			source.m_shots = 0;
			m_slots[fromContext][index].m_autoStocked = 0;
		}
		source.m_weapon = kWeaponNone;
	}
}

void Inventory::SetTotalSlots(::inventory_context context, int count)
{
	const int index = static_cast<int>(context);
	if (count < kSlotsPerContext)
	{
		m_totalSlots[index] = count;
	}
	if (m_selectedSlot[index] >= m_totalSlots[index])
	{
		m_selectedSlot[index] = 0;
	}
}

void Inventory::NextFilledSlot()
{
	const int context = m_context;
	const int current = m_selectedSlot[context];
	int next = current + 1;
	if (next >= m_totalSlots[context])
	{
		next = 0;
	}
	while (next != current)
	{
		if (m_slots[context][next].m_weapon != kWeaponNone)
		{
			m_selectedSlot[context] = next;
			return;
		}
		++next;
		if (next >= m_totalSlots[context])
		{
			next = 0;
		}
	}
}

int Inventory::GetNumUsedSlots()
{
	const int context = m_context;
	int used = 0;
	for (int index = 0; index < m_totalSlots[context]; ++index)
	{
		if (m_slots[context][index].m_weapon != kWeaponNone)
		{
			++used;
		}
	}
	return used;
}

int Inventory::GetNumShotsInSlot(int index)
{
	if (index >= 0 && index < m_totalSlots[m_context] && m_infiniteAmmo[m_context] == 0 &&
		m_slots[m_context][index].m_weapon != kWeaponNone)
	{
		return static_cast<int>(m_slots[m_context][index].m_shots);
	}
	return 0;
}

int Inventory::GetWeaponInSlot(int index) const
{
	const int context = m_context;
	if (index >= 0 && index < m_totalSlots[context])
	{
		return m_slots[context][index].m_weapon;
	}
	return kWeaponNone;
}

int Inventory::GetWeaponAutoStockedInSlot(int index)
{
	const int context = m_context;
	if (index >= 0 && index < m_totalSlots[context])
	{
		return static_cast<int>(m_slots[context][index].m_autoStocked);
	}
	return 0;
}

WeaponLauncherBase* Inventory::GetCurrentWeaponLauncher()
{
	const int context = m_context;
	if (context < kContextCount - 1 + 1 && context < 4 && m_selectedSlot[context] < kSlotsPerContext)
	{
		return static_cast<WeaponLauncherBase*>(m_slots[context][m_selectedSlot[context]].m_pLauncher);
	}
	return 0;
}

int Inventory::IsWeaponReplaceableBySuperPickup() const
{
	const int context = m_context;
	int weapon;
	if (m_totalSlots[context] <= 0)
	{
		weapon = kWeaponNone;
	}
	else
	{
		weapon = m_slots[context][0].m_weapon;
	}

	switch (weapon)
	{
	case ::kWPN_ROCKET_ALLSTAR:
	case ::kWPN_ALLSTAR:
	case ::kWPN_MINE_ALLSTAR:
	case ::kWPN_BLAST_ALLSTAR:
		return 0;
	default:
		return 1;
	}
}

Inventory::Inventory()
{
	Reset();
}

// The inventory's debug switches (group "Inventory" under "RacerParams" of the connection
// listener): infinite ammo for cars and boats. The destructor takes the group
// out again. (The listener is a stub on the PC.)

void Inventory::ExposeVariables() const
{
	SlRcListener* const listener = SlPhysicsManager::ms_pConnectionListener;
	if (listener == 0)
	{
		return;
	}
	void* const parent = listener->AddGroup("RacerParams", 0, 0, 0, 3);
	if (listener->FindGroup("Inventory", parent, false) != 0)
	{
		return;
	}
	void* const group = listener->AddGroup("Inventory", parent, 0, 0, 3);
	Inventory* const self = const_cast<Inventory*>(this);
	listener->AddExposedBool(group, "Infinite_Ammo_Car", &self->m_infiniteAmmo[0], 1, 0);
	listener->AddExposedBool(group, "Infinite_Ammo_Boat", &self->m_infiniteAmmo[2], 1, 0);
}

int Inventory::GetFreeSlot(unsigned int& slotIndex, WeaponType type)
{
	for (int index = 0; index < m_totalSlots[m_context]; ++index)
	{
		if (m_slots[m_context][index].m_weapon == kWeaponNone)
		{
			slotIndex = index;
			return 1;
		}

		if (static_cast<int>(type) == ::kWPN_PURSUIT && index < m_totalSlots[m_context])
		{
			const InventorySlot& slot = m_slots[m_context][index];
			const int weapon = slot.m_weapon;
			const int shots = static_cast<int>(slot.m_shots);
			const int limit = WeaponManager::GetDefaultShotsForWeapon(static_cast<WeaponType>(weapon), m_pOwner);
			if (weapon == ::kWPN_PURSUIT && shots < limit)
			{
				slotIndex = index;
				return 1;
			}
		}
	}
	return 0;
}

int Inventory::AllowPickup()
{
	return m_slots[m_context][m_selectedSlot[m_context]].m_weapon == ::kWPN_PURSUIT || GetCurrentWeaponLauncher() == 0;
}
void Inventory::SendWeaponToHUD(int weapon, int shots, unsigned int flag)
{
	const Racer* const racer = m_pOwner;
	if ((racer->m_statusController.m_activeStatusMask & ::status_AutoPilot) != 0)
	{
		return;
	}

	const HUD::MsgParam params[3] = { HUD::MsgParam(weapon), HUD::MsgParam(shots), HUD::MsgParam(static_cast<int>(flag)) };

	const int view = static_cast<int>(racer->m_view);
	if (view >= 0)
	{
		HUD::HUDManager* const manager = RaceHandler::m_pWorld->m_pHUDManager;
		if (manager->m_instances[view] != 0)
		{
			manager->HandleMessage(HUD::HUD_MSG_PRIMARY_WEAPON_SET, view,
				params, 3);
		}
	}
}

Inventory::~Inventory()
{
	SlRcListener* const listener = SlPhysicsManager::ms_pConnectionListener;
	if (listener != 0)
	{
		void* const parent = listener->FindGroup("RacerParams", 0, false);
		if (parent != 0)
		{
			listener->RemoveGroup("Inventory", parent);
		}
	}
}

bool Inventory::HasEmptySlot(WeaponType type)
{
	unsigned int slot = static_cast<unsigned int>(type);
	return GetFreeSlot(slot, type) ? true : false;
}
void Inventory::UpdateHUD(unsigned int flag) const
{
	Racer* const racer = m_pOwner;
	if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote &&
			static_cast<int>(racer->m_view) >= 0)
	{
		const InventorySlot& slot = m_slots[m_context][m_selectedSlot[m_context]];
		const_cast<Inventory*>(this)->SendWeaponToHUD(slot.m_weapon, static_cast<int>(slot.m_shots), flag);
	}
}

void Inventory::InitialiseService()
{
	Reset();
	ExposeVariables();
	m_initialised = true;
}

// AddWeapon: a weapon into a free slot of the current context (none while the inventory is off): its launcher made when the slot
// has none, the shots (the weapon's default when 0) set on the slot and the launcher, the auto stocked flag kept, the weapon icon
// service told and the HUD updated. A context holding a single weapon selects it. Returns whether a slot was free.

int Inventory::AddWeapon(int weapon, unsigned int shots, Racer* previousOwner, unsigned int autoStocked, unsigned int hudFlags)
{
	if (weapon < 0 || m_hudEnabled == 0)
	{
		return 0;
	}
	unsigned int slot = 0;
	const int found = GetFreeSlot(slot, static_cast<WeaponType>(weapon));
	if (found != 0)
	{
		Racer* const owner = m_pOwner;
		if (shots == 0)
		{
			shots = static_cast<unsigned int>(WeaponManager::GetDefaultShotsForWeapon(static_cast<WeaponType>(weapon), owner));
		}
		InventorySlot& record = m_slots[m_context][static_cast<int>(slot)];
		WeaponLauncherBase* launcher = record.m_pLauncher;
		if (launcher == 0)
		{
			launcher = RaceHandler::m_pWorld->m_pWeaponManager->m_launchers.Create(weapon, m_pOwner);
		}
		if (launcher != 0)
		{
			m_slots[m_context][static_cast<int>(slot)].m_pLauncher = launcher;
			m_slots[m_context][static_cast<int>(slot)].m_weapon = weapon;
			SetNumShots(static_cast<int>(slot), static_cast<WeaponType>(weapon), static_cast<int>(shots));
			m_slots[m_context][static_cast<int>(slot)].m_autoStocked = autoStocked;
			launcher->SetAmmo(shots);
			launcher->SetPreviousOwner(previousOwner);
			WeaponIconService* const icon = static_cast<WeaponIconService*>(m_pOwner->m_services.GetService(ServiceHash_WEAPONICONSERVICE));
			if (icon != 0)
			{
				icon->Activate(static_cast<WeaponType>(weapon));
			}
		}
		UpdateHUD(hudFlags);
	}
	const int context = m_context;
	const int total = m_totalSlots[context];
	int filled = 0;
	if (0 < total)
	{
		for (int i = 0; i < total; ++i)
		{
			if (m_slots[context][i].m_weapon != kWeaponNone)
			{
				++filled;
			}
		}
		if (filled == 1)
		{
			m_selectedSlot[context] = static_cast<int>(slot);
		}
	}
	return found;
}

void Inventory::OnMsg(Message* message)
{
	if (message->m_id != MSG_WEAPON_PICKUP)
	{
		return;
	}

	if (AddWeapon(static_cast<int>(message->m_payload[0]), message->m_payload[1], 0, 0, 0) == 0)
	{
		return;
	}

	const Racer* const racer = m_pOwner;
	const int state = racer->m_control;
	if (state != EControlType_AI && state != EControlType_RemoteAI && state != EControlType_Remote)
	{
		if (RaceHandler::GetIsFinished(racer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pWeaponManager->PlayWeaponAllocationAnnouncerShout(
				static_cast<WeaponType>(message->m_payload[0]), message->m_payload[2], 0x15E);
		}
	}
}

void Inventory::SetActiveContext(::inventory_context context)
{
	OnTransform(static_cast<::inventory_context>(m_context), context);
	Racer* const racer = m_pOwner;
	m_context = static_cast<int>(context);

	if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote &&
			static_cast<int>(racer->m_view) >= 0)
	{
		const InventorySlot& slot = m_slots[static_cast<int>(context)][m_selectedSlot[static_cast<int>(context)]];
		SendWeaponToHUD(slot.m_weapon, static_cast<int>(slot.m_shots), 0);
	}
}

void Inventory::RemoveWeapon(int index)
{
	if (m_slots[m_context][index].m_weapon != kWeaponNone)
	{
		m_lastRemoved = m_slots[m_context][index].m_weapon;
	}
	m_slots[m_context][index].m_weapon = kWeaponNone;
	m_slots[m_context][index].m_shots = 0;

	if (m_slots[m_context][index].m_pLauncher != 0)
	{
		RaceHandler::m_pWorld->m_pWeaponManager->m_launchers.Destroy(m_slots[m_context][index].m_pLauncher);
		m_slots[m_context][index].m_pLauncher = 0;

		WeaponIconService* const icon = static_cast<WeaponIconService*>(m_pOwner->m_services.GetService(ServiceHash_WEAPONICONSERVICE));
		if (icon != 0)
		{
			icon->Deactivate();
		}
	}

	if (m_hudEnabled != 0)
	{
		UpdateHUD(0);
	}
	NextFilledSlot();
}

void Inventory::SendToShared()
{
	const int context = m_context;
	const InventorySlot& slot = m_slots[context][m_selectedSlot[context]];
	m_sSharedSlot.m_weapon = slot.m_weapon;
	m_sSharedSlot.m_shots = slot.m_shots;
	m_sSharedSlot.m_pLauncher = slot.m_pLauncher;
	m_sSharedSlot.m_autoStocked = slot.m_autoStocked;
	RemoveWeapon(m_selectedSlot[m_context]);
}

void Inventory::GetFromShared(InventorySlot* record, int clear)
{
	AddWeapon(record->m_weapon, record->m_shots, 0, 0, 0);

	if (record->m_pLauncher != 0)
	{
		// the racer that held the weapon (through its launcher) and this one both score for the pass
		Racer* const previous = record->m_pLauncher->m_pOwner;
		previous->HandleScoringMessage(kScoringMessage_Shared, 0, 1);
		m_pOwner->HandleScoringMessage(kScoringMessage_Shared, 0, 1);
	}

	if (clear != 0)
	{
		m_sSharedSlot.m_weapon = kWeaponNone;
		m_sSharedSlot.m_shots = 0;
		m_sSharedSlot.m_pLauncher = 0;
		m_sSharedSlot.m_autoStocked = 0;
	}
}

void Inventory::WeaponUsed(int count)
{
	for (int i = 0; i < count; ++i)
	{
		const int context = m_context;
		const int selected = m_selectedSlot[context];
		if (selected >= 0 && selected < m_totalSlots[context] && m_infiniteAmmo[context] == 0 &&
			m_slots[context][selected].m_weapon != kWeaponNone && m_slots[context][selected].m_shots > 0)
		{
			m_slots[m_context][selected].m_shots -= 1;
			// shots still left after the use (0x006CC37B: cmp [slot + 0x18], 0; jbe past the call)
			if (m_slots[m_context][selected].m_shots > 0)
			{
				UpdateHUD(0);
			}
		}
	}
}

void Inventory::ClearEmptySlot()
{
	const int context = m_context;
	if (m_slots[context][m_selectedSlot[context]].m_shots == 0)
	{
		RemoveWeapon(m_selectedSlot[context]);
	}
}

void Inventory::ShareWeapon()
{
	if (m_context == kSharedContext)
	{
		return;
	}
	if (RaceHandler::CoopInventory() == 0)
	{
		return;
	}

	InventorySlot shared = m_sSharedSlot;

	const bool emptySlot =
		m_slots[m_context][m_selectedSlot[m_context]].m_weapon == kWeaponNone;
	if (!emptySlot)
	{
		SendToShared();
	}
	if (shared.m_weapon != kWeaponNone)
	{
		GetFromShared(&shared, emptySlot);
	}

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* racer = RaceHandler::GetCar(i);
		if ((racer->m_statusController.m_activeStatusMask & ::status_AutoPilot) == 0)
		{
			racer = RaceHandler::GetCar(i);
			const int view = static_cast<int>(racer->m_view);
			if (view >= 0)
			{
				const HUD::MsgParam params[2] = { HUD::MsgParam(m_sSharedSlot.m_weapon), HUD::MsgParam(static_cast<int>(m_sSharedSlot.m_shots)) };
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SECONDARY_WEAPON_SET, view,
					params, kHudMessage_WeaponParams);
			}
		}
	}
}
