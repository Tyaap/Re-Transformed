#pragma once
// The table of HUD scene object names (553 records of 0x18 bytes): the object's name and its hash in each of up to five
// HUD scenes (one per view), filled in by HUD::HUDHashMap::Initialise. The record index is the object's HUD::ObjectID.
// The row names: HUDObjectID.h.

#include "HUDObjectID.h"

// one record of the object name table
struct HUDObjectName
{
	const char* m_name;
	unsigned int m_hashes[5];           // one per HUD scene
};

extern HUDObjectName g_HUDObjectNames[553];  // 0x00BD1790

#include "ToolSceneManager.h"
#include "CurrentKeyFrameState.h"
#include "SlCore/Common/SlColour.h"

// sets an object's colour for a viewport: its colour override, and the red, green and blue of its state
inline bool HUD_SetObjectColour(unsigned int viewport, unsigned int object, SlColour<0, 1, 2, 3> colour)
{
	const bool result = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetOverrideType(g_HUDObjectNames[object].m_hashes[viewport], OverrideType_Colour);
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[viewport];
	CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(hash);
	if (state != 0)
	{
		state->m_red = colour.Red();
		state->m_green = colour.Green();
		state->m_blue = colour.Blue();
	}
	return result;
}
