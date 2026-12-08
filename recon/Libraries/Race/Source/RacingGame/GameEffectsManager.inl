#pragma once
// The effects manager's accessors.
#include "GameEffectsManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include "SlRender/Common/SlPrimitive.h"

// The effects' vertex declaration, referenced.
inline SlResPtr<SlVertexDeclaration> GameEffectsManager::GetVertexDeclaration() const
{
	return SlResPtr<SlVertexDeclaration>(m_vertexDeclaration);
}

// the vapour trail definition, referenced
inline SePtr<SeNodeBase> GameEffectsManager::GetVapourTrailDefinition() const
{
	return m_vapourTrailDefinition;
}
