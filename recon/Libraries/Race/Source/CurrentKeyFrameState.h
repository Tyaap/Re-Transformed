#pragma once
// A scene object's current key frame state (0x28 bytes; CObjectEntry::m_state, what
// CObjectEntry::GetKeyFrameState and SceneManager::GetObjectState return): the object's live copy
// of a key frame, so it has the key frame layout. Written by the override types: bit 2 position,
// bit 8 scale, 0xF0 colour.
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffKeyFrame.h"

class CurrentKeyFrameState : public Siff::KeyFrame::KeyFrameData
{
public:
	// the state is (re)set from a key frame
	CurrentKeyFrameState& operator=(const Siff::KeyFrame::KeyFrameData& frame)
	{
		Siff::KeyFrame::KeyFrameData::operator=(frame);
		return *this;
	}
};
