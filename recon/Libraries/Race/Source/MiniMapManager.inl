#pragma once
// Hand-written. The minimap's instance node accessor: a header function; out of line
// on the PC at 0x00861D30, with its only user MiniMapCamera.cpp.
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "MiniMapManager.h"
#include "SeCore/Common/SePtr.h"

inline SePtr<SeInstanceNode > MiniMap::MiniMapManager::GetInstanceNode() const
{
	return SePtr<SeInstanceNode >(m_instanceNode.Get());
}
