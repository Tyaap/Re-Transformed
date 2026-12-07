// PC-only helpers it calls.
// The HUD tuning block: reticule, homing reticule and homing bolt reticule values, then the mini map, racer marker and warning
// indicator setups and (PC only) the tablet layout: eight 0x28 byte layout records (high / medium / low positions and a scale,
// each record's group named by one of its fields) and the map / scoring move / versus bar placement. When loading (flags 0) four
// debug toggles are exposed through the physics manager's connection listener; each change tells every HUD instance to lay
// itself out again (HUD messages HUD_MSG_DISABLE_ELEMENTS, 0x31, 0x32 and 0x30).
// TabletSetup, HUDSetup_RefreshTabletLayout and the stand-in record names are descriptive. The connection listener's AddGroup and
// AddExposedFunction do nothing in this build.
#include "HUDSetup.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/RacingGame/WarningIndicatorService.h"
#include "HUDInstance.h"
#include "Libraries/Race/Source/HUDObjectID.h"
#include "TabletSetup.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"

#include "World.h"
#include "HUDManager.h"

#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/Shared/SlRcListener.h"

namespace
{
	const unsigned int kNumLayouts = 8;
}

HUDSetup::HUDSetup()
	: m_unknown0(36.0f)
	, m_unknown4(0.8f)
	, m_unknown8(90.0f)
	, m_unknownC(1)
	, m_unknown10(4)
	, m_unknown14(1)
	, m_unknown18(1)
	, m_unknown1C(0)
	, m_unknown20(10)
	, m_unknown24(50.0f)
	, m_unknown28(40.0f)
	, m_unknown2C(0)
	, m_unknown30(0.0f)
	, m_unknown34(10.0f)
	, m_unknown38(0)
	, m_unknown3C(40.0f)
	, m_unknown40(100.0f)
	, m_unknown44(0)
	, m_reticuleSize(32.0f)
	, m_reticuleDebugRender(0)
	, m_reticuleTargetLostFeedbackDelay(0.25f)
	, m_rangeMin(15.0f)
	, m_rangeMax(50.0f)
	, m_reticuleTargetSize(72.0f)
	, m_homingBoltTargetLostFeedbackDelay(0.25f)
{
	m_showTouchSetup.m_messageWord = 0x30000;
	m_showTouchSetup.m_messageWord2 = 0x50000;
	m_showTiltSetup.m_messageWord = 0x50000;
	m_showTiltSetup.m_messageWord2 = 0x30000;
	m_hideTiltUI.m_messageWord = 0;
	m_hideTiltUI.m_messageWord2 = 0x70000;
	m_showTiltAndTouchSetup.m_messageWord = 0x70000;
	m_showTiltAndTouchSetup.m_messageWord2 = 0;
}

// tells every HUD instance that a tablet layout toggle changed
void HUDSetup_RefreshTabletLayout(void* toggle)
{
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	HUD::HUDManager* const manager = RaceHandler::m_pWorld->m_pHUDManager;
	for (unsigned int i = 0; i < manager->m_numInstances; ++i)
	{
		HUD::HUDInstance* const hud = manager->m_instances[i];
		if (hud != 0)
		{
			// each of the toggle's words is the parameter of two messages
			const HUDSetupToggle* const words = static_cast<HUDSetupToggle*>(toggle);
			const HUD::MsgParam second(static_cast<int>(words->m_messageWord2));
			const HUD::MsgParam first(static_cast<int>(words->m_messageWord));
			hud->HandleMessage(HUD::HUD_MSG_DISABLE_ELEMENTS, &second, 1);
			hud->HandleMessage(HUD::HUD_MSG_HIDE_ELEMENTS, &second, 1);
			hud->HandleMessage(HUD::HUD_MSG_ENABLE_ELEMENTS, &first, 1);
			hud->HandleMessage(HUD::HUD_MSG_SHOW_ELEMENTS, &first, 1);
		}
	}
}

// the default layout: every record at the origin with scale 1, named after its button, and the map
// / scoring move / versus bar placement
HUD::TabletSetup::TabletSetup()
{
	m_maxYBeforeMapSwitchesToTop = 0.5f;
	m_unknown14C = 0;
	m_leftXOfMapWhenSwitches = 0.125f;
	m_mapVisibility = 1;
	m_scoringMoveVisibility = 1;
	m_topYOfMapWhenSwitches = 0.25f;
	m_mapXScale = 1.0f;
	m_mapYScale = 1.0f;
	m_xOffsetVersusBar = 0.725f;
	m_yOffsetVersusBar = -0.375f;
	m_topOfScoringMove = 0.055f;
	for (unsigned int i = 0; i < kNumLayouts; ++i)
	{
		TabletSetupLayout& layout = m_layouts[i];
		layout.m_position[0][0] = 0.0f;
		layout.m_position[0][1] = 0.0f;
		layout.m_position[1][0] = 0.0f;
		layout.m_position[1][1] = 0.0f;
		layout.m_position[2][0] = 0.0f;
		layout.m_position[2][1] = 0.0f;
		layout.m_scale[0] = 1.0f;
		layout.m_scale[1] = 1.0f;
	}
	m_layouts[0].m_name = "Acceleration";
	m_layouts[0].m_object = HUD::HUD_OBJ_TABLET_ACCELERATION;
	m_layouts[1].m_name = "Pause";
	m_layouts[1].m_object = HUD::HUD_OBJ_TABLET_PAUSE;
	m_layouts[2].m_name = "RearView";
	m_layouts[2].m_object = HUD::HUD_OBJ_TABLET_REAR_VIEW;
	m_layouts[3].m_name = "Steering";
	m_layouts[3].m_object = HUD::HUD_OBJ_TABLET_STEERING;
	m_layouts[4].m_name = "Stunt";
	m_layouts[4].m_object = HUD::HUD_OBJ_TABLET_STUNT;
	m_layouts[5].m_name = "Weapon";
	m_layouts[5].m_object = HUD::HUD_OBJ_TABLET_WEAPON;
	m_layouts[6].m_name = "WeaponBackward";
	m_layouts[6].m_object = HUD::HUD_OBJ_TABLET_WEAPON_BACKWARD;
	m_layouts[7].m_name = "WeaponForward";
	m_layouts[7].m_object = HUD::HUD_OBJ_TABLET_WEAPON_FORWARD;
}

// a button's position for a control mode (0 high, 1 medium, 2 low)
int HUD::TabletSetup::GetPosition(int object, unsigned int mode, float* x, float* y)
{
	if (mode < 3)
	{
		for (unsigned int i = 0; i < kNumLayouts; ++i)
		{
			if (m_layouts[i].m_object == object)
			{
				*x = m_layouts[i].m_position[mode][0];
				*y = m_layouts[i].m_position[mode][1];
				return 1;
			}
		}
	}
	return 0;
}

int HUD::TabletSetup::GetScale(int object, float* x, float* y)
{
	for (unsigned int i = 0; i < kNumLayouts; ++i)
	{
		if (m_layouts[i].m_object == object)
		{
			*x = m_layouts[i].m_scale[0];
			*y = m_layouts[i].m_scale[1];
			return 1;
		}
	}
	return 0;
}

// the map moves aside once the steering control reaches MaxYBeforeMapSwitchesToTop
int HUD::TabletSetup::GetMapOffset(float y, float* offsetX, float* offsetY)
{
	if (y >= m_maxYBeforeMapSwitchesToTop)
	{
		*offsetX = m_leftXOfMapWhenSwitches;
		*offsetY = m_topYOfMapWhenSwitches;
		return 1;
	}
	*offsetX = 0.0f;
	*offsetY = 0.0f;
	return 1;
}

void HUD::TabletSetup::GetMapScale(float* x, float* y)
{
	*x = m_mapXScale;
	*y = m_mapYScale;
}

void HUD::TabletSetup::GetVersusOffset(float* x, float* y)
{
	*x = m_xOffsetVersusBar;
	*y = m_yOffsetVersusBar;
}

void HUD::TabletSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent == 0)
	{
		return;
	}
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "TabletSetup", flags, 1);
	SlXML::AccessGap(group, "MapMisc", flags);
	SlXML::AccessF32(group, "MaxYBeforeMapSwitchesToTop", &m_maxYBeforeMapSwitchesToTop, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "LeftXOfMapWhenSwitches", &m_leftXOfMapWhenSwitches, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "TopYOfMapWhenSwitches", &m_topYOfMapWhenSwitches, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "MapXScale", &m_mapXScale, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "MapYScale", &m_mapYScale, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessBool(group, "MapVisibility", &m_mapVisibility, flags);
	SlXML::AccessF32(group, "TopOfScoringMove", &m_topOfScoringMove, flags, -1.0f, 1.0f, 0.001f);
	SlXML::AccessBool(group, "ScoringMoveVisibility", &m_scoringMoveVisibility, flags);
	SlXML::AccessGap(group, "Versus", flags);
	SlXML::AccessF32(group, "XOffsetVersusBar", &m_xOffsetVersusBar, flags, -1.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "YOffsetVersusBar", &m_yOffsetVersusBar, flags, -1.0f, 1.0f, 0.001f);
	for (unsigned int i = 0; i < kNumLayouts; ++i)
	{
		TabletSetupLayout& layout = m_layouts[i];
		SlXMLAttribute* const entry = SlXML::AccessAttribute(group, layout.m_name, flags, 1);
		SlXML::AccessGap(entry, "Scale", flags);
		SlXML::AccessF32(entry, "X_Scale", &layout.m_scale[0], flags, 0.0f, 2.0f, 0.01f);
		SlXML::AccessF32(entry, "Y_Scale", &layout.m_scale[1], flags, 0.0f, 2.0f, 0.01f);
		SlXML::AccessGap(entry, "PositionLow", flags);
		SlXML::AccessF32(entry, "X_Low", &layout.m_position[2][0], flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessF32(entry, "Y_Low", &layout.m_position[2][1], flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessGap(entry, "PositionMedium", flags);
		SlXML::AccessF32(entry, "X_Mid", &layout.m_position[1][0], flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessF32(entry, "Y_Mid", &layout.m_position[1][1], flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessGap(entry, "PositionHigh", flags);
		SlXML::AccessF32(entry, "X_High", &layout.m_position[0][0], flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessF32(entry, "Y_High", &layout.m_position[0][1], flags, 0.0f, 1.0f, 0.001f);
	}
}

void HUDSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent == 0)
	{
		return;
	}
	SlXML::AccessGap(parent, "Reticule", flags);
	SlXML::AccessF32(parent, "reticule_TargetSize", &m_reticuleSize, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessBool(parent, "reticule_DebugRender", &m_reticuleDebugRender, flags);
	SlXML::AccessF32(parent, "reticule_TargetLostFeedbackDelay", &m_reticuleTargetLostFeedbackDelay, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessGap(parent, "HomingReticule", flags);
	SlXML::AccessF32(parent, "homingReticule_ScaleDistMin", &m_rangeMin, flags, 0.0f, 1000.0f, 1.0f);
	SlXML::AccessF32(parent, "homingReticule_ScaleDistMax", &m_rangeMax, flags, 0.0f, 1000.0f, 1.0f);
	SlXML::AccessGap(parent, "HomingBoltReticule", flags);
	SlXML::AccessF32(parent, "reticule_TargetSize", &m_reticuleTargetSize, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(parent, "reticule_HomingBoltTargetLostFeedbackDelay", &m_homingBoltTargetLostFeedbackDelay, flags, 0.0f, 2.0f, 0.01f);
	m_miniMap.Serialise(parent, flags);
	m_racerMarkers.Serialise(parent, flags);
	m_warningIndicator.Serialise(parent, flags);
	m_tablet.Serialise(parent, flags);
	if (flags == 0)
	{
		void* const group = SlPhysicsManager::ms_pConnectionListener->AddGroup("TabletSetup", 0, 0, 0, 3);
		SlPhysicsManager::ms_pConnectionListener->AddExposedFunction(group, "ShowTouchSetup", HUDSetup_RefreshTabletLayout, &m_showTouchSetup);
		SlPhysicsManager::ms_pConnectionListener->AddExposedFunction(group, "ShowTiltSetup", HUDSetup_RefreshTabletLayout, &m_showTiltSetup);
		SlPhysicsManager::ms_pConnectionListener->AddExposedFunction(group, "ShowTiltAndTouchSetup", HUDSetup_RefreshTabletLayout, &m_showTiltAndTouchSetup);
		SlPhysicsManager::ms_pConnectionListener->AddExposedFunction(group, "HideTiltUI", HUDSetup_RefreshTabletLayout, &m_hideTiltUI);
	}
}
