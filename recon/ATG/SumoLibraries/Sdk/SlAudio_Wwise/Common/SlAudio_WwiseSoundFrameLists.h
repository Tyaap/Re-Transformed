#pragma once
// SlAudio_WwiseSoundFrameLists: the SoundFrame connection's object lists (the AK::SoundFrame list
// interfaces from SFObjects.h), each read one {name, id} item at a time.
// Known: list type 0 = events (UpdateEventList); the other nine follow the order of
// AK::SoundFrame::ISoundFrame's Get*List calls (SF.h), which gives exactly ten list types.
// Unknown: the connection's first three words (never read here).
#include <AK/SoundFrame/SFObjects.h>
#include "SlAudio_Wwise/Common/SlAudio_WwiseSoundFrame.h"

// one SoundFrame object list (an AddRef'd interface or null)
template <class TList>
class SlAudio_WwiseSoundFrameList
{
public:
	// the next object's name and id; {0, 0} and false at the end or without a list
	// (one body for every list type).
	bool Next(SlAudio_WwiseSoundFrameItem& item)
	{
		if (m_pList == 0)
		{
			item.m_pName = 0;
			item.m_id = 0;
			return false;
		}
		auto* const object = m_pList->Next();
		if (object == 0)
		{
			item.m_pName = 0;
			item.m_id = 0;
			return false;
		}
		item.m_pName = object->GetName();
		item.m_id = object->GetID();
		return true;
	}

	void Reset()
	{
		if (m_pList != 0)
		{
			m_pList->Reset();
		}
	}

	TList* m_pList;                                       // +0x00
};

class SlAudio_WwiseSoundFrameLists
{
public:
	unsigned int m_unknown0;                                                     // +0x00
	unsigned int m_unknown4;                                                     // +0x04
	unsigned int m_unknown8;                                                     // +0x08
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::IEventList> m_events;                // +0x0C (type 0)
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::IDialogueEventList> m_dialogueEvents; // +0x10
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::ISoundObjectList> m_soundObjects;    // +0x14
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::IStateGroupList> m_stateGroups;      // +0x18
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::ISwitchGroupList> m_switchGroups;    // +0x1C
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::IGameParameterList> m_gameParameters; // +0x20
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::ITriggerList> m_triggers;            // +0x24
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::IArgumentList> m_arguments;          // +0x28
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::IAuxBusList> m_auxBusses;            // +0x2C
	SlAudio_WwiseSoundFrameList<AK::SoundFrame::IGameObjectList> m_gameObjects;      // +0x30 (type 9)
};
