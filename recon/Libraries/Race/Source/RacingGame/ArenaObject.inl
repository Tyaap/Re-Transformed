#pragma once
#include "Race_GameTypeCaptureChao.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"

// the arena object's node
inline SePtr<SeNodeBase> ArenaObject::GetNode() const
{
	return SePtr<SeNodeBase>(m_entity.Get());
}
