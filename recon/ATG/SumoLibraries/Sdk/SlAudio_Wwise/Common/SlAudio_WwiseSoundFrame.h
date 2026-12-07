#pragma once
// Hand-written; file name Guessed. The SlAudio_Wwise side of the SoundFrame connection, kept apart from
// the SDK list interfaces (SlAudio_WwiseSoundFrameLists.h) so the engine's headers do not take in the SDK.

class SlAudio_WwiseSoundFrameLists;

// one SoundFrame object as read from a list: its name (not owned) and id
struct SlAudio_WwiseSoundFrameItem
{
	const wchar_t* m_pName;                               // +0x00
	unsigned long m_id;                                   // +0x04
};
// Wwise's SoundFrame connection (the editor's view of the project): the object lists, read one item
// at a time by type
class SlAudio_WwiseSoundFrame
{
public:
	// the list types (ResetList / NextItem / UpdateEventList, m_stale / m_lists index), one per SoundFrame object
	// kind; Guessed: the names, from the list each selects
	enum
	{
		kType_Event,
		kType_DialogueEvent,
		kType_SoundObject,
		kType_StateGroup,
		kType_SwitchGroup,
		kType_GameParameter,
		kType_Trigger,
		kType_Argument,
		kType_AuxBus,
		kType_GameObject,
		kNumTypes
	};

	virtual ~SlAudio_WwiseSoundFrame();
	void ResetList(unsigned int type);                                  // 0x005808C0
	bool NextItem(unsigned int type, SlAudio_WwiseSoundFrameItem* item);                      // 0x00580960

	SlAudio_WwiseSoundFrameLists* m_pSoundFrame;        // +0x04
	unsigned int m_unknown8;                             // +0x08
};
