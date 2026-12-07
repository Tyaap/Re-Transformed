// The weapon icon of the HUD: the primary weapon with its multiplier badge, a secondary weapon icon for co-op and a "power up"
// backdrop. State: the object rows of the icon, the multiplier badge and two related pieces, the primary weapon and its count,
// the current texture's weapon, the multiplier mode, whether the multiplier badge is animating, whether the weapon is
// overridden, whether the co-op layout is in use.
// Identifiers that are not from the matched symbols are descriptive: the g_HUDPowerUp* tables (per view object hashes; the scene
// objects they name are not known), kTexture_* hashes (name hashes of textures whose strings are not known, except
// "HUD_Power_Up_Red_Pickup.tga"), GetSceneManager and the locals.
// HUD::SetObjectTextureByRow is named in w31.manual.csv.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ToolSceneManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_PowerUp.h"
#include "HUDObjectNames.h"
#include "HUD_functions.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const unsigned int kNoWeapon = 0xFFFFFFFF;
		const unsigned int kWeapon_Special = 0x36;

		const unsigned int kTexture_Empty = 0xD013B903;
		const unsigned int kTexture_Default = 0xEBEC9A6C;

		const unsigned int kBadgeFadeA = 0x78ACADB9;
		const unsigned int kBadgeFadeB = 0xED5FEB19;
	}

	HUDObject_PowerUp::HUDObject_PowerUp(unsigned int index)
		: HUDObject("PowerUp", index, HUD::HUD_OBJ_WEAPON_V2,
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_START),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_END),
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END)
	{
		m_overrideShowObject = 8;
		m_overrideHideObjectA = 9;
		m_overrideHideObjectB = 0xB;
		m_unknown38 = 0xC;
		m_weapon = kNoWeapon;
		m_count = 0;
	}

	void HUDObject_PowerUp::ShowPowerUP(unsigned int show)
	{
		if (show != 0)
		{
			if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
			{
				ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_V2].m_hashes[m_viewColumn], true);
				if (m_coopInventory != 0)
				{
					ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_RING].m_hashes[m_viewColumn], true);
					ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_BACK_BACK].m_hashes[m_viewColumn], true);
					ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_POWERUP_TOP_GROUP_SWITCH].m_hashes[m_viewColumn], true);
					ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_POWERUP_TOP_GROUP_SWITCH].m_hashes[m_viewColumn], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
				}
				else
				{
					ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_BACK_GROUP].m_hashes[m_viewColumn], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
				}
			}
		}
		else
		{
			ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_V2].m_hashes[m_viewColumn], true);
			if (m_coopInventory != 0)
			{
				ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_POWERUP_TOP_GROUP_SWITCH].m_hashes[m_viewColumn], true);
			}
		}
	}

	void HUDObject_PowerUp::Hide(unsigned int immediate)
	{
		HUDObject::Hide(immediate);

		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_V2].m_hashes[m_viewColumn], immediate != 0);
		if (m_coopInventory != 0)
		{
			ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_POWERUP_TOP_GROUP_SWITCH].m_hashes[m_viewColumn], true);
		}
	}

	bool HUDObject_PowerUp::ChangeWeaponTexture(HUD::ObjectID object, unsigned int weapon)
	{
		bool changed = object != HUD::HUD_OBJ_BOTTOM_ICON_SWITCH;
		if (changed)
		{
			m_textureWeapon = weapon;
		}

		const unsigned int view = m_viewColumn;
		const unsigned int row = static_cast<unsigned int>(object);

		switch (weapon)
		{
		case ::kWPN_ROCKET:
		case ::kWPN_ROCKET_ALT:
		case ::kWPN_ARENA_ROCKET:
		case ::kWPN_TORPEDO:
		case ::kWPN_TORPEDO_ALT:
		case ::kWPN_ARENA_TORPEDO:
		case KWPN_RC_HOMING_MISSILE:
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[row].m_hashes[view], kTexture_Default);
			return changed;
		case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
			SetObjectTextureByRow(view, row, 0x32241CAF);
			return changed;
		case ::kWPN_NON_HOMING_ROCKET:
		case ::kWPN_NON_HOMING_ROCKET_ALT:
		case ::kWPN_ARENA_NON_HOMING_ROCKET:
		case ::kWPN_WATER_ICE_CANNON:
		case ::kWPN_AIR_ICE_CANNON:
			SetObjectTextureByRow(view, row, 0x599BF8BD);
			return changed;
		case ::kWPN_ROCKET_ALLSTAR:
		case ::kWPN_ALLSTAR:
		case ::kWPN_MINE_ALLSTAR:
		case ::kWPN_BLAST_ALLSTAR:
			changed = false;
			break;
		case ::kWPN_FLIPPY:
			SetObjectTextureByRow(view, row, 0x58564BBA);
			return changed;
		case ::kWPN_FLIPPY_ALT:
			SetObjectTextureByRow(view, row, 0x58564BBA);
			return changed;
		case ::kWPN_BOOST:
			SetObjectTextureByRow(view, row, 0xA9C2AA2D);
			return changed;
		case ::kWPN_SHIELD:
			SetObjectTextureByRow(view, row, 0x8F65CB89);
			return changed;
		case ::kWPN_MINE:
			SetObjectTextureByRow(view, row, 0x5498EF80);
			return changed;
		case ::kWPN_FIREWORK:
			SetObjectTextureByRow(view, row, 0x1CBBCD44);
			return changed;
		case ::kWPN_BLAST:
			SetObjectTextureByRow(view, row, 0x97438DAE);
			return changed;
		case ::kWPN_WARP:
			SetObjectTextureByRow(view, row, 0xBDD97F9C);
			return changed;
		case ::kWPN_TIME:
			SetObjectTextureByRow(view, row, 0x7DFC2858);
			return changed;
		case ::kWPN_SUPER_GLOVE:
			SetObjectTextureByRow(view, row, 0xA5AEF56B);
			return changed;
		case ::kWPN_PURSUIT:
			SetObjectTextureByRow(view, row, 0x4D266539);
			return changed;
		case kWeapon_Special:
			SetObjectTextureByRow(view, row, 0x24C39249);
			return changed;
		default:
			break;
		}

		ToolSceneManager()->SetNewTexture(g_HUDObjectNames[row].m_hashes[view], kTexture_Empty);
		return changed;
	}

	void HUDObject_PowerUp::ChangeMultTexture(HUD::ObjectID object, unsigned int multiplier)
	{
		unsigned int texture;
		switch (multiplier)
		{
		case 2: texture = 0x452F2A61; break;
		case 3: texture = 0x51290439; break;
		case 4: texture = 0x5EDDFA73; break;
		case 5: texture = 0xF7E2F11C; break;
		case 6: texture = 0x37F4C378; break;
		case 7: texture = 0x8F2B810E; break;
		case 8: texture = 0x61B2CCC4; break;
		case 9: texture = 0x7C3EF963; break;
		default:
		{
			const unsigned int hidden = g_HUDObjectNames[static_cast<unsigned int>(object)].m_hashes[m_viewColumn];
			SceneManager* const hideScenes = ToolSceneManager();
			hideScenes->HideObject(hidden, true);
			return;
		}
		}
		const unsigned int textured = g_HUDObjectNames[static_cast<unsigned int>(object)].m_hashes[m_viewColumn];
		SceneManager* const textureScenes = ToolSceneManager();
		textureScenes->SetNewTexture(textured, texture);
	}

	void HUDObject_PowerUp::OverrideWeapon(unsigned int enable, unsigned int texture)
	{
		if (enable != 0)
		{
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON].m_hashes[m_viewColumn], texture);
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_TRANS_1].m_hashes[m_viewColumn], texture);
			if (m_weaponOverridden == 0)
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_V2].m_hashes[m_viewColumn], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
			}
			ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_V2].m_hashes[m_viewColumn], true);
			ToolSceneManager()->ShowObject(g_HUDObjectNames[m_overrideShowObject].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectA].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectB].m_hashes[m_viewColumn], true);
			m_weaponOverridden = 1;
			return;
		}

		if (m_weaponOverridden != 0)
		{
			const int view = m_viewColumn;
			const unsigned int redPickup = Hash("HUD_Power_Up_Red_Pickup.tga");
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_TRANS_1].m_hashes[view], redPickup);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideShowObject].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectA].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectB].m_hashes[m_viewColumn], true);
		}
		m_weaponOverridden = 0;
	}

	void HUDObject_PowerUp::Update(float deltaTime)
	{
		HUDObject::Update(deltaTime);

		if (m_badgeAnimating == 0)
		{
			return;
		}

		const unsigned int badge = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_MULTIPLE].m_hashes[m_viewColumn];
		if (ToolSceneManager()->IsObjectActive(badge))
		{
			return;
		}

		m_badgeAnimating = 0;
		if (m_lastCount != 1 && m_lastCount != 0)
		{
			ChangeMultTexture(HUD::HUD_OBJ_WEAPON_MULTIPLE, m_count);
			const unsigned int weaponMultiple = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_MULTIPLE].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(weaponMultiple, kBadgeFadeA, kBadgeFadeB, PLAYBACK_LINEAR, true);
			return;
		}
		ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_MULTIPLE].m_hashes[m_viewColumn], true);
	}

	void HUDObject_PowerUp::SetSecondaryWeapon(unsigned int weapon, unsigned int count)
	{
		ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_BOTTOM_ICON_SWITCH].m_hashes[m_viewColumn], true);
		ChangeWeaponTexture(HUD::HUD_OBJ_BOTTOM_ICON_SWITCH, weapon);
	}

	void HUDObject_PowerUp::Reset()
	{
		HUDObject::Reset();

		if (RaceHandler::CoopInventory() != 0)
		{
			ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_BOTTOM_ICON_SWITCH].m_hashes[m_viewColumn], true);
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_BOTTOM_ICON_SWITCH].m_hashes[m_viewColumn], kTexture_Empty);
		}

		m_textureWeapon = kNoWeapon;
		m_lastCount = 1;

		if (m_on != 0 && RaceHandler::m_eRaceSituation <= ::eRaceSituation_Racing)
		{
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideShowObject].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectB].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectA].m_hashes[m_viewColumn], true);
			m_lastCount = 0;
			m_textureWeapon = kNoWeapon;
			m_weapon = kNoWeapon;
			m_count = 0;
		}

		m_badgeAnimating = 0;
		m_unknown54 = 1;
		m_weaponOverridden = 0;
		const int coop = RaceHandler::CoopInventory();
		m_unknown4C = 0;
		m_coopInventory = coop;

		if (coop != 0)
		{
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_TOP_ICON_SWITCH].m_hashes[m_viewColumn], kTexture_Empty);
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_BOTTOM_ICON_SWITCH].m_hashes[m_viewColumn], kTexture_Empty);
		}
	}

	void HUDObject_PowerUp::Show(unsigned int immediate)
	{
		if (RaceHandler::m_eRaceSituation < ::eRaceSituation_Racing)
		{
			m_showPending = 1;
			return;
		}

		HUDObject::Show(immediate);

		if (m_coopInventory == 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_BACK_GROUP].m_hashes[m_viewColumn], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_RING].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_BACK_BACK].m_hashes[m_viewColumn], true);
			ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_POWERUP_TOP_GROUP_SWITCH].m_hashes[m_viewColumn], true);
			ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_POWERUP_TOP_GROUP_SWITCH].m_hashes[m_viewColumn], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);

			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				Racer* const racer = RaceHandler::GetCar(i);
				const int racerView = static_cast<int>(racer->m_view);
				if (m_viewColumn == racerView)
				{
					RaceHandler::GetCar(i)->GetGamepad();
					break;
				}
			}
		}

		if (m_showPending != 0)
		{
			ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_TRANS_1].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_FLARE_WEAPON].m_hashes[m_viewColumn], true);
			if (m_lastCount > 1)
			{
				ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_MULTIPLE].m_hashes[m_viewColumn], true);
			}
		}

		SetPrimaryWeapon(m_weapon, m_count, 0);
	}

// SetPrimaryWeapon (while the object is on and the race not over): no weapon (or one outside the
// table but the 0x36 special) hides the icon, its frame and the multiplier badge. Otherwise the
// power up shows; a new weapon swaps both textures and (when it has one) plays the icon in
// (0xE2BE7156 for the second slot, else 0xB2244A6D) and shows its pieces. A changed count shows
// the multiplier badge with its pulse (0x73934B35 -> 0x315BEE8D) when more than one (now or
// before), except for the all star weapons (0x10, 0x15, 0x19, 0x1F), which never show it.
	void HUDObject_PowerUp::SetPrimaryWeapon(unsigned int weapon, unsigned int count, unsigned int secondSlot)
	{
		if (m_on == 0 || ::eRaceSituation_Racing < RaceHandler::m_eRaceSituation)
		{
			return;
		}
		bool hideBadge = false;
		if ((weapon != kNoWeapon && weapon < ::kWPN_MAX_TYPES) || weapon == kWeapon_Special)
		{
			ShowPowerUP(1);
			if (m_textureWeapon != weapon)
			{
				ChangeWeaponTexture(HUD::HUD_OBJ_WEAPON_TRANS_2, weapon);
				if (ChangeWeaponTexture(HUD::HUD_OBJ_WEAPON, weapon))
				{
					unsigned int from = HUDHash_ANIM_ON_START;
					if (secondSlot != 0)
					{
						from = HUDHash_KEYFRAME_1;
					}
					ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_V2].m_hashes[m_viewColumn], from, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
					ToolSceneManager()->ShowObject(g_HUDObjectNames[m_overrideShowObject].m_hashes[m_viewColumn], true);
					ToolSceneManager()->ShowObject(g_HUDObjectNames[m_overrideHideObjectB].m_hashes[m_viewColumn], true);
					ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_TRANS_1].m_hashes[m_viewColumn], true);
					ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_FLARE_WEAPON].m_hashes[m_viewColumn], true);
				}
				else
				{
					ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideShowObject].m_hashes[m_viewColumn], true);
					ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectB].m_hashes[m_viewColumn], true);
				}
			}
			if (m_count == count)
			{
				hideBadge = count < 2;
			}
			else
			{
				switch (weapon)
				{
				case ::kWPN_ROCKET_ALLSTAR:
				case ::kWPN_ALLSTAR:
				case ::kWPN_MINE_ALLSTAR:
				case ::kWPN_BLAST_ALLSTAR:
					m_badgeAnimating = 0;
					ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectA].m_hashes[m_viewColumn], true);
					break;
				default:
					if (1 < count || 1 < m_lastCount)
					{
						ToolSceneManager()->ShowObject(g_HUDObjectNames[m_overrideHideObjectA].m_hashes[m_viewColumn], true);
						ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_MULTIPLE].m_hashes[m_viewColumn], 0x73934B35, 0x315BEE8D, PLAYBACK_LINEAR, true);
						m_badgeAnimating = 1;
					}
					else
					{
						hideBadge = true;
					}
					break;
				}
			}
			if (hideBadge)
			{
				ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectA].m_hashes[m_viewColumn], true);
				m_badgeAnimating = 0;
			}
		}
		else
		{
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideShowObject].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectB].m_hashes[m_viewColumn], true);
			ToolSceneManager()->HideObject(g_HUDObjectNames[m_overrideHideObjectA].m_hashes[m_viewColumn], true);
		}
		m_textureWeapon = weapon;
		m_weapon = weapon;
		m_lastCount = count;
		m_count = count;
	}
}
