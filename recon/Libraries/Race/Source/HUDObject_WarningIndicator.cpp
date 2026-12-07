// Resetting the warning indicator resets the HUD object and then its own state.
#include "CurrentKeyFrameState.h"
#include "ToolSceneManager.h"

#include "HUDObject_WarningIndicator.h"
#include "HUDObjectNames.h"
#include "WarningIndicatorParams.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDObject_NameTag.h"
#include "HUD_functions.h"
#include <math.h>
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void HUD::HUDObject_WarningIndicator::Reset()
{
	HUDObject::Reset();
	InternalReset();
}

float g_HUD_IncomingOffsetX = 44.0f;                                   // 0x00B77874
float g_HUD_IncomingOffsetY = 33.0f;                                   // 0x00B77934
float g_HUD_IncomingOffsetZ = 33.0f;                                  // 0x00B779A0
float g_HUD_WarningBlinkTime = 0.2f;                                  // 0x00B779A4  (0.2)
float g_HUD_WarningFlashTime = 1.0f;                                  // 0x00B779A8
unsigned int g_HUD_LockOnColourBreaking = 0xFF2AFA00;                 // 0x00B779C8
unsigned int g_HUD_LockOnColourLocked = 0xFF002AE5u;                               // 0x00B779CC

namespace
{
	const unsigned int kNumMarkers = 8;
	const int kNoObject = 0x229;                // the spare HUD object: a marker that shows nothing
}

// Update (while the object is on): the eight markers' flash timers and the indicator's flash
// timer run down to 0; the blink timer restarts at 0.2 s
// whenever it runs out.
void HUD::HUDObject_WarningIndicator::Update(float dt)
{
	if (m_on == 0)
	{
		return;
	}
	HUDObject::Update(dt);
	for (unsigned int i = 0; i < kNumMarkers; ++i)
	{
		float& timer = m_markers[i].m_flashTimer;
		if (0.0f < timer)
		{
			timer = timer - dt;
			if (timer < 0.0f)
			{
				timer = 0.0f;
			}
		}
	}
	if (0.0f < m_flashTimer)
	{
		m_flashTimer = m_flashTimer - dt;
		if (m_flashTimer <= 0.0f)
		{
			m_flashTimer = 0.0f;
		}
	}
	m_blinkTimer = m_blinkTimer - dt;
	if (m_blinkTimer <= 0.0f)
	{
		m_blinkTimer = g_HUD_WarningBlinkTime;
	}
}

// SetMarker: one incoming marker takes its parameters.
void HUD::HUDObject_WarningIndicator::SetMarker(const HUD::WarningIndicatorParams* params, int index)
{
	if (m_on != 0)
	{
		m_markers[index].SetParams(*params);
	}
}

// on while the flash timer is in the first half of its period
int HUD::HUDObject_IncomingMarker::IsFlashOn() const
{
	if (m_flashPeriod <= 0.0f)
	{
		return 0;
	}
	return m_flashTimer < m_flashPeriod * 0.5f ? 0 : 1;
}

void HUD::HUDObject_WarningIndicator::SetLockOn(int index, float x, float y, float rotation, Racer* racer)
{
	const bool shielded = racer != 0 && (racer)->m_hitTimer1 < 0.1f;
	const HUD::WarningIndicatorLockState previous = m_lockState;
	unsigned int icon = 0;
	HUD::WarningIndicatorLockState state = previous;
	bool settle = false;
	if (index != -1)
	{
		if (m_markers[index].m_opacity <= 0.0f)
		{
			if (previous == WarningIndicatorLockState_On)
			{
				state = WarningIndicatorLockState_Breaking;
				m_flashTimer = g_HUD_WarningFlashTime;
				m_blinkTimer = g_HUD_WarningBlinkTime;
			}
			settle = true;
		}
		else
		{
			icon = m_markers[index].m_weaponIcon;
			state = WarningIndicatorLockState_On;
		}
	}
	else
	{
		if (previous == WarningIndicatorLockState_On)
		{
			if (shielded)
			{
				state = WarningIndicatorLockState_Hidden;
			}
			else
			{
				state = WarningIndicatorLockState_Breaking;
				m_flashTimer = g_HUD_WarningFlashTime;
				m_blinkTimer = g_HUD_WarningBlinkTime;
			}
		}
		settle = true;
	}
	if (settle && (m_flashTimer == 0.0f || state == WarningIndicatorLockState_Breaking))
	{
		state = WarningIndicatorLockState_Hidden;
	}

	if (previous != state || m_lockRefresh != 0)
	{
		const unsigned int reticle = g_HUDObjectNames[HUD::HUD_OBJ_VEHICLE_LOCK_ON].m_hashes[m_viewColumn];
		if (state == WarningIndicatorLockState_Hidden)
		{
			ToolSceneManager()->HideObject(reticle, true);
		}
		else
		{
			ToolSceneManager()->ShowObject(reticle, true);
		}
		m_lockState = state;
	}
	if (m_lockState == WarningIndicatorLockState_Hidden)
	{
		m_lockRefresh = 0;
		return;
	}
	CurrentKeyFrameState* const reticleState = ToolSceneManager()->GetObjectState(g_HUDObjectNames[HUD::HUD_OBJ_VEHICLE_LOCK_ON].m_hashes[m_viewColumn]);
	if (reticleState == 0)
	{
		m_lockRefresh = 0;
		return;
	}
	const unsigned int colour = m_lockState == WarningIndicatorLockState_On ? g_HUD_LockOnColourLocked : g_HUD_LockOnColourBreaking;
	if (m_lockState == WarningIndicatorLockState_Breaking)
	{
		ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_ARROW].m_hashes[m_viewColumn], 0x44D15374);
		ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_ON_ARROW_BACK].m_hashes[m_viewColumn], 0x759F4E52);
		if (m_blinkTimer > g_HUD_WarningBlinkTime * 0.5f)
		{
			ToolSceneManager()->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_EXCLAMATION].m_hashes[m_viewColumn], true);
		}
		else
		{
			ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_EXCLAMATION].m_hashes[m_viewColumn], true);
		}
	}
	else
	{
		if (index != -1 && m_markers[index].IsFlashOn())
		{
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_ARROW].m_hashes[m_viewColumn], 0xF31FDDE3);
		}
		else
		{
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_ARROW].m_hashes[m_viewColumn], 0xD777391A);
		}
		ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_ON_ARROW_BACK].m_hashes[m_viewColumn], 0xBE7EDC6B);
		ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_EXCLAMATION].m_hashes[m_viewColumn], true);
	}

	float screenX = x;
	float screenY = y;
	HUD::HUDObject_NameTag::GetScreenSpacePositions(screenX, screenY, 0, racer, m_viewColumn,
		m_eObjectID);
	float scale;
	if (m_lockState == WarningIndicatorLockState_Breaking)
	{
		scale = 1.0f;
		rotation = 0.0f;
	}
	else
	{
		scale = m_markers[index].m_scale;
	}
	reticleState->m_alpha = 0xFF;
	reticleState->m_rotation = rotation;
	reticleState->m_x = screenX;
	reticleState->m_y = screenY;
	if (index != -1 && m_lockState != WarningIndicatorLockState_Breaking)
	{
		reticleState->m_alpha = m_markers[index].m_opacity > 0.0f ? 0xFF : 0;
	}
	reticleState->m_scaleX = scale;
	reticleState->m_scaleY = scale;
	ToolSceneManager()->SetOverrideType(g_HUDObjectNames[HUD::HUD_OBJ_VEHICLE_LOCK_ON].m_hashes[m_viewColumn], static_cast<OverrideType>(OverrideType_Position | OverrideType_Rotation | OverrideType_Scale | OverrideType_Alpha));

	const int pieces[2] = { 0x20C, 0x20A };
	for (unsigned int i = 0; i < 2; ++i)
	{
		const unsigned int object = g_HUDObjectNames[pieces[i]].m_hashes[m_viewColumn];
		CurrentKeyFrameState* const pieceState = ToolSceneManager()->GetObjectState(object);
		if (pieceState != 0)
		{
			pieceState->m_red = static_cast<unsigned char>(colour);
			pieceState->m_green = static_cast<unsigned char>(colour >> 8);
			pieceState->m_blue = static_cast<unsigned char>(colour >> 16);
			ToolSceneManager()->SetOverrideType(g_HUDObjectNames[pieces[i]].m_hashes[m_viewColumn], OverrideType_Colour);
		}
	}

	CurrentKeyFrameState* const iconState = ToolSceneManager()->GetObjectState(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_EXCLAMATION].m_hashes[m_viewColumn]);
	if (iconState != 0)
	{
		float iconScale = (scale == 0.0f ? 1.0f : 1.0f / scale) * 0.6f;
		if (scale < 0.65f)
		{
			float shrink = scale / 0.65f;
			if (shrink < 0.0f)
			{
				shrink = 0.0f;
				iconScale = shrink * iconScale;
			}
			else if (shrink < 1.0f)
			{
				iconScale = shrink * iconScale;
			}
			else
			{
				iconScale = iconScale * 1.0f;
			}
		}
		iconState->m_scaleX = iconScale;
		iconState->m_scaleY = iconScale;
		iconState->m_rotation = -reticleState->m_rotation;
		ToolSceneManager()->SetOverrideType(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_EXCLAMATION].m_hashes[m_viewColumn], static_cast<OverrideType>(OverrideType_Rotation | OverrideType_Scale));
	}
	if (icon == 0)
	{
		static const unsigned int origTexture = Hash("Droplets_Weapon_Lock_Exclamation.tga");   // 0x00BD509C, guard 0x00BD50A0
		ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_EXCLAMATION].m_hashes[m_viewColumn], origTexture);
	}
	else
	{
		ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_LOCK_TOP_EXCLAMATION].m_hashes[m_viewColumn], icon);
	}
	m_lockRefresh = 0;
}

HUD::HUDObject_IncomingMarker::HUDObject_IncomingMarker()
{
	m_object = kNoObject;
	m_arrow = kNoObject;
	m_icon = kNoObject;
	m_unknown14 = kNoObject;
	m_view = 0;
	Reset();
}

void HUD::HUDObject_IncomingMarker::Reset()
{
	m_opacity = 0.0f;
	m_scale = 1.0f;
	m_refreshArrow = 1;
	m_flashPeriod = 0.0f;
	m_flashTimer = 0.0f;
	const int object = m_object;
	if (object == kNoObject)
	{
		return;
	}
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[m_view];
	CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(hash);
	if (state != 0)
	{
		state->m_alpha = 0;
		const unsigned int again = g_HUDObjectNames[m_object].m_hashes[m_view];
		ToolSceneManager()->SetOverrideType(again, OverrideType_Alpha);
	}
}

void HUD::HUDObject_WarningIndicator::InternalReset()
{
	HUD::HUDObject_IncomingMarker* marker = m_markers;
	int count = 8;
	do
	{
		marker->Reset();
		++marker;
	} while (--count != 0);
	m_blinkTimer = 0.0f;
	m_lockState = WarningIndicatorLockState_Hidden;
	m_flashTimer = 0.0f;
	m_lockRefresh = 1;
	const unsigned int flash = g_HUDObjectNames[HUD::HUD_OBJ_VEHICLE_LOCK_ON].m_hashes[m_viewColumn];
	ToolSceneManager()->HideObject(flash, true);
}

void HUD::HUDObject_WarningIndicator::Show(unsigned int)
{
	const unsigned int indicator = g_HUDObjectNames[HUD::HUD_OBJ_LOCK_ON_GROUP].m_hashes[m_viewColumn];
	ToolSceneManager()->ShowObject(indicator, true);
	const unsigned int again = g_HUDObjectNames[HUD::HUD_OBJ_LOCK_ON_GROUP].m_hashes[m_viewColumn];
	SceneManager* const keyScenes = ToolSceneManager();
	keyScenes->SetToKeyframe(again, HUDHash_ON, true);
	InternalReset();
}

// HUDObject_IncomingMarker::SetParams: the marker of an incoming weapon (not the spare marker,
// object 0x229) keeps the shortest flash period it is given (the timer restarts with it) and the
// opacity; a visible marker is placed at the weapon's screen position (through the racer's view),
// sized, turned towards it (its angle + pi) and offset by its size; its arrow turns the other way
// at the icon scale; its icon flashes between the two warning textures (or shows the droplet
// texture when it is a droplet), in the locked colour; the arrow's texture follows the weapon's
// icon.
void HUD::HUDObject_IncomingMarker::SetParams(const HUD::WarningIndicatorParams& params)
{
	if (m_object == kNoObject)
	{
		return;
	}
	if (m_flashTimer <= 0.0f || m_flashTimer > params.m_flashPeriod)
	{
		m_flashPeriod = params.m_flashPeriod;
		m_flashTimer = params.m_flashPeriod;
	}
	m_opacity = params.m_alpha;
	CurrentKeyFrameState* state = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetObjectState(g_HUDObjectNames[m_object].m_hashes[m_view]);
	if (state != 0)
	{
		SceneManager* scenes;
		unsigned int object;
		int overrideType;
		if (params.m_alpha > 0.0f)
		{
			m_scale = params.m_scale;
			float x = params.m_x;
			float y = params.m_y;
			unsigned char view[16];
			HUD::HUDObject_NameTag::GetScreenSpacePositions(x, y, view, params.m_pViewRacer, m_view, static_cast<HUD::ObjectID>(m_object));
			const float angle = params.m_rotation + kPi;
			state->m_x = x;
			state->m_y = y;
			state->m_alpha = params.m_onScreen == 0 ? static_cast<unsigned char>(static_cast<int>(params.m_alpha * 255.0f)) : 0;
			state->m_z = fabsf(params.m_depth);
			state->m_scaleX = m_scale;
			state->m_scaleY = m_scale;
			state->m_rotation = angle;
			HUD::HUDObject_NameTag::OffsetXYByRotation(angle, -g_HUD_IncomingOffsetX * m_scale, g_HUD_IncomingOffsetY * m_scale,
				-g_HUD_IncomingOffsetZ * m_scale, view, &state->m_x, &state->m_y);
			CurrentKeyFrameState* const arrow = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetObjectState(g_HUDObjectNames[m_arrow].m_hashes[m_view]);
			if (arrow != 0)
			{
				arrow->m_rotation = -angle;
				arrow->m_scaleX = params.m_iconScale;
				arrow->m_scaleY = params.m_iconScale;
				const unsigned int arrowObject = g_HUDObjectNames[m_arrow].m_hashes[m_view];
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetOverrideType(arrowObject, static_cast<OverrideType>(OverrideType_Rotation | OverrideType_Scale));
			}
			if (params.m_droplet != 0)
			{
				const unsigned int icon = g_HUDObjectNames[m_icon].m_hashes[m_view];
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetNewTexture(icon, 0x74F65BB8);
			}
			else if (IsFlashOn())
			{
				HUD::SetObjectTextureByRow(m_view, m_icon, 0xF31FDDE3);
			}
			else
			{
				HUD::SetObjectTextureByRow(m_view, m_icon, 0x9CF7CA35);
			}
			CurrentKeyFrameState* const iconState = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetObjectState(g_HUDObjectNames[m_icon].m_hashes[m_view]);
			const unsigned int colour = g_HUD_LockOnColourLocked;
			if (iconState != 0)
			{
				iconState->m_red = static_cast<unsigned char>(colour);
				iconState->m_green = static_cast<unsigned char>(colour >> 8);
				iconState->m_blue = static_cast<unsigned char>(colour >> 16);
				const unsigned int iconObject = g_HUDObjectNames[m_icon].m_hashes[m_view];
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetOverrideType(iconObject, OverrideType_Colour);
			}
			object = g_HUDObjectNames[m_object].m_hashes[m_view];
			scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			overrideType = 0x18E;
		}
		else
		{
			state->m_alpha = 0;
			object = g_HUDObjectNames[m_object].m_hashes[m_view];
			scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			overrideType = 0x80;
		}
		scenes->SetOverrideType(object, static_cast<OverrideType>(overrideType));
	}
	if (m_refreshArrow != 0 || m_weaponIcon != params.m_icon)
	{
		const unsigned int weapon = params.m_icon;
		m_weaponIcon = weapon;
		const unsigned int arrowObject = g_HUDObjectNames[m_arrow].m_hashes[m_view];
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetNewTexture(arrowObject, weapon);
	}
	m_refreshArrow = 0;
}

// The destructor: the eight incoming markers are destroyed (the vector destructor iterator, last to first), then the HUD
// object goes.
HUD::HUDObject_WarningIndicator::~HUDObject_WarningIndicator()
{
}

HUD::HUDObject_WarningIndicator::HUDObject_WarningIndicator(unsigned int view)
	: HUDObject("WarningIndicator", view, HUD::HUD_OBJ_LOCK_ON_GROUP,
		HUDHash_None, HUDHash_None,
		HUDHash_None, HUDHash_None)
{
	const unsigned int indicator = g_HUDObjectNames[HUD::HUD_OBJ_NEW_WARNING_INDICATOR].m_hashes[view];
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(indicator, true);
	for (unsigned int i = 0; i < kNumMarkers; ++i)
	{
		HUD::HUDObject_IncomingMarker& marker = m_markers[i];
		marker.m_icon = 0x1F9 + i;
		marker.m_unknown14 = 0x201 + i;
		marker.m_object = 0x1E9 + i;
		marker.m_arrow = 0x1F1 + i;
		marker.m_view = view;
	}
	InternalReset();
}
