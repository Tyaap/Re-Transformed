#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CallbackObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "HUDSetup.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "World.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_MiniMap.h"
#include "MiniMapManager.h"
#include "SlMaths/Common/SlSimd.h"
#include "ToolSceneManager.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "HUDObjectNames.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_FramePositions.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

namespace
{
	const unsigned int kNumItems = 26;
	const unsigned int kItemType_First = HUD::HUD_OBJ_MINI_MAP_ICON_00;

	const unsigned int kAnim_Flash = HUDHash_KEYFRAME_8;
	const unsigned int kAnim_FlashTrack = HUDHash_KEYFRAME_9;
}

// The icons (26 items of 0x40 bytes: the type, the scene object hash (the hex back by default), shown, scale, offset, colour,
// opacity). InternalReset also clears the map viewport. Update (while the HUD object is on and no full screen map shows): the
// map viewport is worked out, the game type fills the icons (at most 26) and sets the clip radius (1 without a game type);
// every icon is updated, those past the filled ones hidden first. An icon's opacity eases to 1 while shown and to 0 otherwise
// at the HUD setup's in and out rates.
static float clipRadiusScale = 1.0f;  // 0x00B7849C

// not in the original: in the drawing group (SeTickRate::g_hudPerFrame) the icons are placed at each display frame
// through the map's view as the frame draws it (MiniMapInstance.cpp), not moved along their 60 Hz screen velocity
bool MiniMap_FrameViewMatrix(SlSimdMath::SlMatrix4& view);
namespace
{
	SlSimdMath::SlMatrix4 g_MiniMap_iconView;
	unsigned int g_MiniMap_iconViewSet = 0;
}

namespace HUD
{
	void HUDObject_MiniMap::CalcClipPos(SlSimdMath::SlVector4& clip, const SlSimdMath::SlVector4& world)
	{
		using namespace SlSimdMath;
		const MiniMap::MiniMapManager* const miniMap = RaceHandler::m_pWorld->m_pMiniMapManager;
		const SlVec view = TransformPoint(SlVec(world), g_MiniMap_iconViewSet != 0 ? g_MiniMap_iconView : miniMap->m_camera.m_view);
		const SlVec projected = TransformPoint(view, miniMap->m_camera.m_projection);
		projected.Store(clip);
		(SlVec::Splat(1.0f / clip.W()) * projected).Store(clip);
	}

	void HUDObject_MiniMap::OnTransitionOnStart()
	{
		RaceHandler::m_pWorld->m_pMiniMapManager->m_callback.m_active = 1;
	}

	void HUDObject_MiniMap::Show(unsigned int instant)
	{
		HUDObject::Show(instant);
		if (RaceHandler::m_pWorld->m_pMiniMapManager->m_isFinale != 0)
		{
			const unsigned int panel = g_HUDObjectNames[HUD::HUD_OBJ_MAP_STATIC_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(panel, instant != 0);
		}
	}

	void HUDObject_MiniMap::Hide(unsigned int instant)
	{
		HUDObject::Hide(instant);
		const unsigned int panel = g_HUDObjectNames[HUD::HUD_OBJ_MAP_STATIC_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(panel, instant != 0);
	}

	// writes an icon's position, rotation, scale, alpha and frame straight into its scene object
	void HUDObject_MiniMap::OverrideKeyframe(HUD::ObjectID object, const SlSimdMath::SlVector4& position, float depth,
		float scale, float alpha, float rotation)
	{
		unsigned int hash = g_HUDObjectNames[object].m_hashes[m_viewColumn];
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(hash);
		state->m_x = position.X();
		state->m_y = position.Y();
		state->m_z = depth;
		state->m_scaleX = scale;
		state->m_scaleY = scale;

		float alpha255 = alpha * 255.0f;
		if (alpha255 < 0.0f)
		{
			alpha255 = 0.0f;
		}
		else if (alpha255 > 255.0f)
		{
			alpha255 = 255.0f;
		}
		state->m_alpha = static_cast<unsigned char>(static_cast<unsigned int>(alpha255));
		state->m_rotation = rotation;

		if (rotation == 0.0f)
		{
			const unsigned int hash = g_HUDObjectNames[object].m_hashes[m_viewColumn];
			ToolSceneManager()->SetOverrideType(hash, static_cast<OverrideType>(OverrideType_Position | OverrideType_Scale | OverrideType_Alpha | OverrideType_Depth));
		}
		else
		{
			const unsigned int hash = g_HUDObjectNames[object].m_hashes[m_viewColumn];
			ToolSceneManager()->SetOverrideType(hash, static_cast<OverrideType>(OverrideType_Position | OverrideType_Rotation |
				OverrideType_Scale | OverrideType_Alpha | OverrideType_Depth));
		}
	}
	void Minimap_Item::UpdateOpacityMul(unsigned int hide, float dt)
	{
		if (hide == 0 && m_shown != 0)
		{
			SlMoveTowards(&m_opacity, 1.0f, GameDatabase::m_HUDSetup->m_miniMap.m_iconFadeInSpeed * dt);
			return;
		}
		const float step = GameDatabase::m_HUDSetup->m_miniMap.m_iconFadeOutSpeed * dt;
		if (m_opacity < 0.0f)
		{
			m_opacity = m_opacity + step;
			if (m_opacity > 0.0f)
			{
				m_opacity = 0.0f;
			}
		}
		else if (m_opacity > 0.0f)
		{
			m_opacity = m_opacity - step;
			if (m_opacity < 0.0f)
			{
				m_opacity = 0.0f;
			}
		}
	}

	Minimap_Item::Minimap_Item()
	{
		Reset();
	}

	// the defaults of an icon (once-only hash of the hex back)
	void Minimap_Item::Reset()
	{
		static unsigned int DefaultIconTexture = Hash("HUD_Pixel_HexBack");
		m_alpha = 1.0f;
		m_icon = DefaultIconTexture;
		m_shown = 0;
		m_depth = 1.0f;
		m_scale = 1.0f;
		m_position = g_SlVector4_Origin;
		m_marked = 0;
		m_rotation = 0.0f;
		m_opacity = 0.0f;
	}

	HUDObject_MiniMap::HUDObject_MiniMap(unsigned int index)
		: HUDObject("MiniMap", index, HUD::HUD_OBJ_MINI_MAP_GROUP,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
		for (unsigned int i = 0; i < kNumItems; ++i)
		{
			m_items[i].m_type = kItemType_First + i;
		}
		InternalReset();
	}

	void HUDObject_MiniMap::InternalReset()
	{
		for (int i = 0; i < 4; ++i)
		{
			m_viewport[i] = 0.0f;
		}
		for (unsigned int i = 0; i < kNumItems; ++i)
		{
			m_items[i].Reset();
		}
	}

	void HUDObject_MiniMap::Update(float dt)
	{
		if (m_on == 0)
		{
			return;
		}
		HUD::HUDObject::Update(dt);
		if (RaceHandler::m_pWorld->m_pMiniMapManager->m_isFinale != 0)
		{
			return;
		}
		CalcMiniMapViewport(&m_viewport.X());
		g_MiniMap_iconViewSet = SeTickRate::g_inFrameUpdate != 0 && MiniMap_FrameViewMatrix(g_MiniMap_iconView) ? 1u : 0u;
		Race_GameTypeBase* const gameType = RaceHandler::m_pGameType;
		clipRadiusScale = 1.0f;
		unsigned int count = 0;
		if (gameType != 0)
		{
			count = gameType->UpdateMiniMapIcons(m_items, kNumItems, m_viewColumn);
			clipRadiusScale = gameType->GetMiniMapClipRadius();
			if (count >= kNumItems)
			{
				count = kNumItems;
			}
		}
		for (unsigned int i = 0; i < count; ++i)
		{
			UpdateIcon(m_items[i], dt);
		}
		for (unsigned int i = count; i < kNumItems; ++i)
		{
			m_items[i].m_shown = 0;
			UpdateIcon(m_items[i], dt);
		}
		g_MiniMap_iconViewSet = 0;
	}

	// a projected position (-1 .. 1, y up) to a position inside the viewport
	// rectangle (x, y, width, height), less an offset.
	void HUDObject_MiniMap::CalcScreenPos(SlSimdMath::SlVector4& screen, const SlSimdMath::SlVector4& projected, const SlSimdMath::SlVector4& viewport,
		float offsetX, float offsetY)
	{
		using namespace SlSimdMath;
		(SlVec::Splat(0.5f) * (SlVec(projected) + SlVec(cOne))).Store(screen);
		screen.Y() = 1.0f - screen.Y();
		(SlVec(viewport.Z(), viewport.W(), 1.0f, 1.0f) * screen + SlVec(viewport.X() - offsetX, viewport.Y() - offsetY, 0.0f, 0.0f)).Store(screen);
	}

	// Reset: the HUD object and the mini map's own state reset, the 26 icon objects hide, and the panel shows
	// and plays its loop when the full screen map is up (else it hides).
	void HUDObject_MiniMap::Reset()
	{
		HUDObject::Reset();
		InternalReset();
		const HUD::Minimap_Item* item = m_items;
		for (int i = static_cast<int>(kNumItems); i != 0; --i)
		{
			const unsigned int hash = g_HUDObjectNames[item->m_type].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(hash, true);
			++item;
		}
		if (RaceHandler::m_pWorld->m_pMiniMapManager->m_isFinale != 0)
		{
			const unsigned int panel = g_HUDObjectNames[HUD::HUD_OBJ_MAP_STATIC_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(panel, true);
			const unsigned int again = g_HUDObjectNames[HUD::HUD_OBJ_MAP_STATIC_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(again, HUDHash_LOOP_START, HUDHash_LOOP_START, HUDHash_LOOP_END,
				PLAYBACK_LINEAR, -1, true);
			return;
		}
		const unsigned int panel = g_HUDObjectNames[HUD::HUD_OBJ_MAP_STATIC_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(panel, true);
	}

	// CalcMiniMapViewport: the viewport of the HUD's map panel (by the HUD's viewport) in screen units: its left/top and
	// width/height to its right/bottom, the vertical ones scaled by the panel's aspect (1 / its scene's aspect value, taken
	// once); without the panel the whole 256 x 256 map.
	void HUDObject_MiniMap::CalcMiniMapViewport(float* viewport)
	{
		const unsigned int hash = g_HUDObjectNames[HUD::HUD_OBJ_MAP_QUAD].m_hashes[m_viewColumn];
		const CCallbackObject* const panel = static_cast<CCallbackObject*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetSumoObject(hash));
		if (panel != 0)
		{
			static float inverseScreenAspectY = 1.0f / panel->m_pScene->m_transforms[2].m_matrix[4];
			viewport[0] = panel->m_corners[0].m_x;
			viewport[1] = inverseScreenAspectY * panel->m_corners[0].m_y;
			viewport[2] = panel->m_corners[2].m_x - viewport[0];
			viewport[3] = inverseScreenAspectY * panel->m_corners[2].m_y - viewport[1];
			return;
		}
		viewport[0] = 0.0f;
		viewport[1] = 0.0f;
		viewport[2] = 256.0f;
		viewport[3] = 256.0f;
	}

	void HUDObject_MiniMap::UpdateIcon(HUD::Minimap_Item& item, float dt)
	{
		using namespace SlSimdMath;
		unsigned int object = g_HUDObjectNames[item.m_type].m_hashes[m_viewColumn];
		if (ToolSceneManager()->GetObjectState(object) != 0)
		{
			const HUDSetup* const setup = GameDatabase::m_HUDSetup;
			SlVector4 clip;
			SlVector4 screen;
			CalcClipPos(clip, item.m_position);
			CalcScreenPos(screen, clip, m_viewport, setup->m_miniMap.m_iconOffsetX,
				setup->m_miniMap.m_iconOffsetY);
			const float distanceSq = LengthSq3(SlVec(clip)).X();
			const float range = setup->m_miniMap.m_iconClipRadius;
			item.UpdateOpacityMul(clipRadiusScale * range * range < distanceSq, dt);
			if (item.m_opacity != 0.0f)
			{
				const float alpha = item.m_alpha * item.m_opacity;
				OverrideKeyframe(static_cast<HUD::ObjectID>(item.m_type), screen, item.m_depth, item.m_scale, alpha, item.m_rotation);
				// not in the original: the icon is drawn at the frame's time, with the map (ST_FramePositions.h; placed at
				// each display frame in the drawing group)
				if (SeTickRate::g_inFrameUpdate == 0)
				{
					SumoToolFrame_Track(g_HUDObjectNames[item.m_type].m_hashes[m_viewColumn], SumoToolFrame_Position | SumoToolFrame_Rotation);
				}
				const unsigned int texture = item.m_icon;
				object = g_HUDObjectNames[item.m_type].m_hashes[m_viewColumn];
				ToolSceneManager()->SetNewTexture(object, texture);
				if (item.m_marked != 0)
				{
					object = g_HUDObjectNames[item.m_type].m_hashes[m_viewColumn];
					if (!ToolSceneManager()->IsObjectActive(object))
					{
						object = g_HUDObjectNames[item.m_type].m_hashes[m_viewColumn];
						ToolSceneManager()->PlayObjectAnimByHash(object, kAnim_Flash, kAnim_FlashTrack, PLAYBACK_LINEAR, true);
					}
					item.m_marked = 0;
				}
				object = g_HUDObjectNames[item.m_type].m_hashes[m_viewColumn];
				ToolSceneManager()->ShowObject(object, true);
				return;
			}
		}
		object = g_HUDObjectNames[item.m_type].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(object, true);
	}
}
