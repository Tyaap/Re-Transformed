#pragma once
#include "SeCore/Common/SePtr.h"
#include "GenHashTable_HUDHashes.h"
#include "MsgID.h"
#include "HUDMsgID.h"

class CObjectEntry;

class Racer;
class SlRenderContext;
namespace HUD { class DisplayListNode; }
namespace HUD { class HUDObject; }
namespace HUD { class MsgParam; }

namespace HUD
{
// the elements' indices in HUDInstance::m_elements (the element table gives each its flag); Guessed: the names (what each index holds)
enum HUDElement
{
	HUDElement_Position,
	HUDElement_MiniMap,
	HUDElement_PowerUp,
	HUDElement_StarBar,
	HUDElement_AirReticules,
	HUDElement_LaserReticule,
	HUDElement_Reticule,
	HUDElement_HomingReticule,
	HUDElement_HomingBoltReticule,
	HUDElement_SmallAirReticule,
	HUDElement_WarningIndicator,
	HUDElement_NameTags,
	HUDElement_NavTags,
	HUDElement_PlaceholderText,
	HUDElement_HealthBar,
	HUDElement_Timer,
	HUDElement_DriftScore,
	HUDElement_VersusScore,
	HUDElement_TimeAttack,
	HUDElement_TimeAttackWT,
	HUDElement_RingRace,
	HUDElement_CentralText,
	HUDElement_ChickenLegHealth,
	HUDElement_ChickenLegBoost,
	HUDElement_Chao,
	HUDElement_Shinobi,
	HUDElement_DRCReticule,
	HUDElement_Tutorial,
	HUDElement_SuperSnazzyText,
	HUDElement_Revive,
	HUDElement_Eliminated,
	HUDElement_LetterBox,
	HUDElement_VersusBar,
	HUDElement_ScoringMoveText,
	HUDElement_Battle,
	HUDElement_PlayerHealth,
	HUDElement_BadnikHealth,
	HUDElement_Mods,
	HUDElement_TabletAcceleration,
	HUDElement_TabletPause,
	HUDElement_TabletRearView,
	HUDElement_TabletSteering,
	HUDElement_TabletStunt,
	HUDElement_TabletWeapon,
	HUDElement_TabletWeaponBack,
	HUDElement_TabletWeaponForward,
	HUDElement_Count
};

// the elements' flags (g_HUD_ElementFlags; the modes' GameInfo::m_flags). Guessed: the names (after the elements that have them).
enum
{
	HUDElementFlag_Position = 1,
	HUDElementFlag_MiniMap = 2,
	HUDElementFlag_PowerUp = 4,
	HUDElementFlag_StarBar = 8,
	HUDElementFlag_AirReticules = 0x10,
	HUDElementFlag_LaserReticule = 0x20,
	HUDElementFlag_Reticule = 0x40,
	HUDElementFlag_HomingReticule = 0x80,
	HUDElementFlag_HomingBolt = 0x100,
	HUDElementFlag_SmallAirReticule = 0x200,
	HUDElementFlag_WarningIndicator = 0x400,
	HUDElementFlag_NameTags = 0x800,
	HUDElementFlag_NavTags = 0x1000,
	HUDElementFlag_PlaceholderText = 0x2000,
	HUDElementFlag_ModeElements = 0x4000,
	HUDElementFlag_CentralText = 0x8000,
	HUDElementFlag_TabletControls = 0x10000,
	HUDElementFlag_TouchControls = 0x20000,
	HUDElementFlag_TiltControls = 0x40000,
	HUDElementFlag_TabletRearView = 0x80000
};

class HUDInstance
{
public:
	void Show() const;  // 0x0066F5D0
	void Hide() const;  // 0x0066F600
	void HideElements(unsigned int mask);  // 0x0066F630
	void ShowElements(unsigned int mask);  // 0x0066F680
	void EnableElements(unsigned int mask);  // 0x0066F6D0
	void DisableElements(unsigned int mask);  // 0x0066F710
	void Reset();  // 0x0066F750
	void Setup(unsigned int);  // 0x0066F790
	void OnDestroyCleanup(SlRenderContext&, void*);  // 0x0066F7D0
	void StartTransition(unsigned int transition);  // 0x0066F800
	int IsTransitionActive() const;  // 0x0066F840
	void OnTransform(Racer& racer);  // 0x0066F880
	void Destroy();  // 0x0066FB80
	HUDInstance(unsigned int viewport);  // 0x0066FDF0
	~HUDInstance();  // 0x0066FE50
	void HandleMessage(HUD::MsgID id, const HUD::MsgParam* params, unsigned int count);  // 0x0066FE70
	void OnLapComplete(Racer& racer);  // 0x00672E10
	void Update(float dt);  // 0x00672F20
	void Create(unsigned int enabled, GenHashTable_HUDHashes scene);  // 0x00673360

	unsigned int m_viewport; // +0x0
	int m_mode; // +0x4
	float m_transitionTimer; // +0x8
	float m_transitionDelay; // +0xC
	Racer* m_pRacer; // +0x10
	unsigned int m_driveModeLayout; // +0x14
	HUD::HUDObject* m_elements[HUDElement_Count]; // +0x18
	SePtr<HUD::DisplayListNode> m_displayList; // +0xD0
	unsigned int m_sceneHash; // +0xD8
};
}

CObjectEntry* HUD_GetSumoObject(unsigned int viewport, unsigned int object);  // 0x0066FA80
bool HUD_SetObjectKeyframe(unsigned int viewport, unsigned int object, unsigned int keyA, unsigned int keyB, float time);  // 0x0066F9C0

bool HUD_SetObjectText(unsigned int viewport, unsigned int object, unsigned int text);
