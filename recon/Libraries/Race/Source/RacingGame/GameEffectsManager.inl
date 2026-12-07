#pragma once
// Hand-written. The effects manager's accessors: header functions; out of line on
// the PC with their first users: GetVertexDeclaration 0x006665F0 (DriftZone.cpp), GetVapourTrailDefinition
// 0x007D9670 (GenericWeaponEffect.cpp).
#include "GameEffectsManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include "SlRender/Common/SlPrimitive.h"

// The effects' vertex declaration, referenced.
inline SlResPtr<SlVertexDeclaration> GameEffectsManager::GetVertexDeclaration() const
{
	return SlResPtr<SlVertexDeclaration>(m_vertexDeclaration);
}

// the vapour trail definition (+0x2098), referenced
inline SePtr<SeNodeBase > GameEffectsManager::GetVapourTrailDefinition() const
{
	return m_vapourTrailDefinition;
}
