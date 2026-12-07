#pragma once
// Hand-written. The arena object's node: a header function; out of line on the PC
// at 0x0076FC50, with its first user Race_GameTypeCaptureChao.cpp.
#include "Libraries/Race/Source/RacingGame/Race_GameTypeCaptureChao.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"

// the arena object's node (+0x4)
inline SePtr<SeNodeBase > ArenaObject::GetNode() const
{
	return SePtr<SeNodeBase >(m_entity.Get());
}
